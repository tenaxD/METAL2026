#include "TD_PathFollowerComponent.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "TD_EnemyPath.h"

namespace
{
	/** Below this share of its top speed a follower counts as blocked. */
	constexpr float BlockedSpeedShare = 0.15f;

	/** How quickly a follower speeds up again after braking. */
	constexpr float SpeedRecoveryRate = 4.f;

	TAutoConsoleVariable<bool> CVarTDDebugPaths(
		TEXT("TD.DebugPaths"),
		false,
		TEXT("Draws where each path follower is steering. Green is walking at full speed, red is slowed down."));
}

UTD_PathFollowerComponent::UTD_PathFollowerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UTD_PathFollowerComponent::StartFollowing(ATD_EnemyPath* InPath, float InLaneOffset)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !IsValid(InPath))
	{
		return;
	}

	Path = InPath;
	LaneOffset = InLaneOffset;
	TargetLateral = InLaneOffset;
	DistanceAlongPath = Path->FindClosestDistance(Pawn->GetActorLocation());
	bReachedPathEnd = false;

	GetWorld()->GetSubsystem<UTD_PathCrowdSubsystem>()->Register(this);
	SetComponentTickEnabled(true);
}

void UTD_PathFollowerComponent::StopFollowing()
{
	SetComponentTickEnabled(false);

	if (UTD_PathCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UTD_PathCrowdSubsystem>())
	{
		Crowd->Unregister(this);
	}
}

void UTD_PathFollowerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopFollowing();

	Super::EndPlay(EndPlayReason);
}

void UTD_PathFollowerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	APawn* Pawn = Cast<APawn>(GetOwner());
	const UPawnMovementComponent* Movement = Pawn ? Pawn->GetMovementComponent() : nullptr;
	if (!Movement || !IsValid(Path) || DeltaTime <= 0.f)
	{
		return;
	}

	const FVector Location = Pawn->GetActorLocation();
	const float PreviousDistance = DistanceAlongPath;
	DistanceAlongPath = Path->TrackDistance(Location, DistanceAlongPath);

	const float PathLength = Path->GetLength();
	if (DistanceAlongPath >= PathLength - Path->GetEndReachDistance())
	{
		StopFollowing();
		bReachedPathEnd = true;
		OnPathEndReached.Broadcast();
		return;
	}

	const FTD_PathFrame Here = Path->GetFrameAt(DistanceAlongPath);
	LateralOffset = FVector::DotProduct(Location - Here.Location, Here.Right);

	float SpeedScale = 1.f;
	float SidePush = 0.f;
	ApplyNeighbours(Location, Here, SpeedScale, SidePush);

	// Use the width just ahead, so followers have already moved in when the corridor narrows.
	const float AheadDistance = FMath::Min(DistanceAlongPath + LookAhead, PathLength);
	const float MaxLateral = FMath::Max(Path->GetHalfWidthAt(AheadDistance) - PersonalRadius, 0.f);

	const float ProgressSpeed = (DistanceAlongPath - PreviousDistance) / DeltaTime;
	UpdateDetour(ProgressSpeed, Movement->GetMaxSpeed(), MaxLateral, DeltaTime);

	const float WantedLateral = LaneOffset + DetourOffset + SidePush * SidePushDistance;
	TargetLateral = FMath::Clamp(FMath::FInterpTo(TargetLateral, WantedLateral, DeltaTime, LateralResponse), -MaxLateral, MaxLateral);

	// Brake straight away, but pick up speed gently so a queue doesn't stutter.
	SmoothedSpeedScale = SpeedScale < SmoothedSpeedScale
		? SpeedScale
		: FMath::FInterpTo(SmoothedSpeedScale, SpeedScale, DeltaTime, SpeedRecoveryRate);

	const FTD_PathFrame Ahead = Path->GetFrameAt(AheadDistance);
	const FVector Target = Ahead.Location + Ahead.Right * TargetLateral;
	const FVector Direction = (Target - Location).GetSafeNormal2D();

	// Braking only slows forward progress: a stopped follower can still step sideways.
	const float SideInput = FMath::Clamp((TargetLateral - LateralOffset) / LookAhead, -1.f, 1.f);
	Pawn->AddMovementInput(Direction * SmoothedSpeedScale + Here.Right * SideInput * (1.f - SmoothedSpeedScale));

#if ENABLE_DRAW_DEBUG
	if (CVarTDDebugPaths.GetValueOnGameThread())
	{
		DrawDebugLine(GetWorld(), Location, Target, SmoothedSpeedScale < 1.f ? FColor::Red : FColor::Green);
	}
#endif
}

void UTD_PathFollowerComponent::ApplyNeighbours(const FVector& Location, const FTD_PathFrame& Here, float& OutSpeedScale, float& OutSidePush) const
{
	const UTD_PathCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UTD_PathCrowdSubsystem>();

	for (const UTD_PathFollowerComponent* Other : Crowd->GetFollowers())
	{
		if (Other == this)
		{
			continue;
		}

		FVector ToOther = Other->GetOwner()->GetActorLocation() - Location;
		ToOther.Z = 0.f;

		const double DistanceSquared = ToOther.SizeSquared();
		if (DistanceSquared > FMath::Square(NeighbourRange))
		{
			continue;
		}

		// Near in the world but far along the same path: the path crosses itself here.
		if (Other->Path == Path && FMath::Abs(Other->DistanceAlongPath - DistanceAlongPath) > NeighbourRange * 2.f)
		{
			continue;
		}

		const float Forward = FVector::DotProduct(ToOther, Here.Forward);
		const float Side = FVector::DotProduct(ToOther, Here.Right);
		const float BodyWidth = PersonalRadius + Other->PersonalRadius;
		const float MinDistance = BodyWidth + SpacingGap;

		if (Forward > 0.f && FMath::Abs(Side) < BodyWidth + SpacingGap * 0.5f)
		{
			OutSpeedScale = FMath::Min(OutSpeedScale, FMath::Clamp((Forward - MinDistance) / BrakeDistance, 0.f, 1.f));
		}

		const float Distance = FMath::Sqrt(DistanceSquared);
		if (Distance < MinDistance)
		{
			// Exactly in line: the IDs decide, so the two pick opposite sides.
			const float AwayFromOther = FMath::Abs(Side) > 1.f
				? -FMath::Sign(Side)
				: (GetUniqueID() < Other->GetUniqueID() ? 1.f : -1.f);

			OutSidePush += AwayFromOther * (1.f - Distance / MinDistance);
		}
	}
}

void UTD_PathFollowerComponent::UpdateDetour(float ProgressSpeed, float MaxSpeed, float MaxLateral, float DeltaTime)
{
	if (ProgressSpeed > MaxSpeed * BlockedSpeedShare)
	{
		BlockedTime = 0.f;
		DetourDirection = 0.f;
		DetourOffset = FMath::FInterpConstantTo(DetourOffset, 0.f, DeltaTime, DetourSpeed * 0.5f);
		return;
	}

	BlockedTime += DeltaTime;
	if (BlockedTime < BlockedTimeBeforeDetour)
	{
		return;
	}

	if (DetourDirection == 0.f)
	{
		// Head for the side with more room. On the centre line either side is as good.
		DetourDirection = FMath::Abs(LateralOffset) > 1.f
			? -FMath::Sign(LateralOffset)
			: (GetUniqueID() % 2 == 0 ? 1.f : -1.f);
	}

	DetourOffset = FMath::Clamp(DetourOffset + DetourDirection * DetourSpeed * DeltaTime, -MaxLateral - LaneOffset, MaxLateral - LaneOffset);

	// Reached the edge of the corridor without getting free, so try the other side.
	if (FMath::Abs(LaneOffset + DetourOffset) >= MaxLateral)
	{
		DetourDirection = -DetourDirection;
	}
}
