#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "TD_PathFollowerComponent.generated.h"

class ATD_EnemyPath;
class UTD_PathFollowerComponent;
struct FTD_PathFrame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTD_OnPathEndReached);

/** Every follower currently walking in this world, on any path, so they can keep clear of each other. */
UCLASS()
class METAL2026_API UTD_PathCrowdSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void Register(UTD_PathFollowerComponent* Follower) { Followers.AddUnique(Follower); }
	void Unregister(UTD_PathFollowerComponent* Follower) { Followers.RemoveSingleSwap(Follower); }

	const TArray<TObjectPtr<UTD_PathFollowerComponent>>& GetFollowers() const { return Followers; }

private:
	UPROPERTY()
	TArray<TObjectPtr<UTD_PathFollowerComponent>> Followers;
};

/**
 * Walks the owning pawn along an ATD_EnemyPath in its own lane, without running into other followers.
 * It only steers: the pawn's movement component still handles speed, gravity and slopes.
 */
UCLASS(ClassGroup = (TD), meta = (BlueprintSpawnableComponent))
class METAL2026_API UTD_PathFollowerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTD_PathFollowerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Starts walking from wherever the pawn is. LaneOffset is the sideways distance from the centre line. */
	UFUNCTION(BlueprintCallable, Category = "TD|Path")
	void StartFollowing(ATD_EnemyPath* InPath, float InLaneOffset);

	UFUNCTION(BlueprintCallable, Category = "TD|Path")
	void StopFollowing();

	/** True once the pawn has got to the end of the path, until StartFollowing is called again. */
	UFUNCTION(BlueprintPure, Category = "TD|Path")
	bool HasReachedPathEnd() const { return bReachedPathEnd; }

	/** Fired once when the pawn gets to the end of the path. */
	UPROPERTY(BlueprintAssignable, Category = "TD|Path")
	FTD_OnPathEndReached OnPathEndReached;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Half the width of the body. Followers keep at least this far from each other's centres, plus SpacingGap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "1"))
	float PersonalRadius = 45.f;

	/** Free space kept between two bodies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "0"))
	float SpacingGap = 20.f;

	/** Starts slowing down this far before reaching the follower in front. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "1"))
	float BrakeDistance = 120.f;

	/** Other followers further away than this are ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "1"))
	float NeighbourRange = 300.f;

	/** Steers towards the point this far ahead on the path. Higher gives wider, smoother turns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "1"))
	float LookAhead = 150.f;

	/** How far out of its lane a follower may be pushed by neighbours. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "0"))
	float SidePushDistance = 120.f;

	/** How quickly the follower moves to a new sideways position. Lower is smoother. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "0.1"))
	float LateralResponse = 3.f;

	/** Seconds of barely moving before the follower starts stepping sideways around whatever blocks it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "0"))
	float BlockedTimeBeforeDetour = 0.6f;

	/** How fast the follower steps sideways around something, in cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "1"))
	float DetourSpeed = 150.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Path")
	TObjectPtr<ATD_EnemyPath> Path;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Path")
	float LaneOffset = 0.f;

	/** Progress along the path. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Path")
	float DistanceAlongPath = 0.f;

	/** Actual sideways distance from the centre line. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Path")
	float LateralOffset = 0.f;

private:
	/** Slows down for followers in front (OutSpeedScale) and moves away from ones too close (OutSidePush). */
	void ApplyNeighbours(const FVector& Location, const FTD_PathFrame& Here, float& OutSpeedScale, float& OutSidePush) const;

	void UpdateDetour(float ProgressSpeed, float MaxSpeed, float MaxLateral, float DeltaTime);

	float TargetLateral = 0.f;
	float SmoothedSpeedScale = 1.f;
	float DetourOffset = 0.f;
	float DetourDirection = 0.f;
	float BlockedTime = 0.f;
	bool bReachedPathEnd = false;
};
