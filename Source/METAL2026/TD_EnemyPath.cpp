#include "TD_EnemyPath.h"

#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ATD_EnemyPath::ATD_EnemyPath()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalMat(TEXT("/Game/TowerDefense/Materials/M_TD_Metal.M_TD_Metal"));

	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);

	RoadMesh = CubeMesh.Object;
	RoadMaterial = MetalMat.Object;
}

void ATD_EnemyPath::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITORONLY_DATA
	// Shows the corridor width around the spline in the level editor.
	Spline->bShouldVisualizeScale = true;
	Spline->ScaleVisualizationWidth = PathHalfWidth;
#endif

	RebuildRoad();
}

void ATD_EnemyPath::RebuildRoad()
{
	// The pieces are marked as made by the construction script, so finding them like this also
	// catches pieces from before a reload, not just the ones made by this instance.
	TInlineComponentArray<USplineMeshComponent*> OldPieces(this);
	for (USplineMeshComponent* Piece : OldPieces)
	{
		if (Piece->IsCreatedByConstructionScript())
		{
			Piece->DestroyComponent();
		}
	}

	if (!RoadMesh)
	{
		return;
	}

	const FBox MeshBounds = RoadMesh->GetBoundingBox();
	const FVector MeshSize = MeshBounds.GetSize();
	if (MeshSize.Y <= 0.f || MeshSize.Z <= 0.f)
	{
		return;
	}

	const float Length = GetLength();
	const int32 PieceCount = FMath::Max(1, FMath::CeilToInt(Length / RoadPieceLength));
	const float Step = Length / PieceCount;
	const float HeightScale = RoadThickness / MeshSize.Z;

	// Stretch the mesh to the corridor width, then shift it so it is centred on the spline
	// with its top surface exactly at the spline (offsets are in cm, after scaling).
	auto ScaleAt = [&](float Distance)
	{
		return FVector2D(GetHalfWidthAt(Distance) * 2.f / MeshSize.Y, HeightScale);
	};
	auto OffsetAt = [&](float Distance)
	{
		const FVector2D Scale = ScaleAt(Distance);
		return FVector2D(-MeshBounds.GetCenter().Y * Scale.X, -MeshBounds.Max.Z * Scale.Y);
	};

	for (int32 Index = 0; Index < PieceCount; ++Index)
	{
		const float Start = Index * Step;
		const float End = Start + Step;

		USplineMeshComponent* Piece = NewObject<USplineMeshComponent>(this);
		Piece->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Piece->SetMobility(Spline->Mobility);
		Piece->SetupAttachment(Spline);
		Piece->SetStaticMesh(RoadMesh);
		if (RoadMaterial)
		{
			Piece->SetMaterial(0, RoadMaterial);
		}
		Piece->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

		Piece->SetStartAndEnd(
			Spline->GetLocationAtDistanceAlongSpline(Start, ESplineCoordinateSpace::Local),
			Spline->GetDirectionAtDistanceAlongSpline(Start, ESplineCoordinateSpace::Local) * Step,
			Spline->GetLocationAtDistanceAlongSpline(End, ESplineCoordinateSpace::Local),
			Spline->GetDirectionAtDistanceAlongSpline(End, ESplineCoordinateSpace::Local) * Step,
			false);
		Piece->SetStartScale(ScaleAt(Start), false);
		Piece->SetEndScale(ScaleAt(End), false);
		Piece->SetStartOffset(OffsetAt(Start), false);
		Piece->SetEndOffset(OffsetAt(End), false);
		Piece->UpdateMesh();

		Piece->RegisterComponent();
	}
}

float ATD_EnemyPath::GetLength() const
{
	return Spline->GetSplineLength();
}

float ATD_EnemyPath::GetHalfWidthAt(float Distance) const
{
	return PathHalfWidth * FMath::Max(Spline->GetScaleAtDistanceAlongSpline(Distance).Y, 0.f);
}

FTD_PathFrame ATD_EnemyPath::GetFrameAt(float Distance) const
{
	FTD_PathFrame Frame;
	Frame.Location = Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
	Frame.Forward = Spline->GetDirectionAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World).GetSafeNormal2D();
	Frame.Right = FVector(-Frame.Forward.Y, Frame.Forward.X, 0.f);
	return Frame;
}

float ATD_EnemyPath::FindClosestDistance(const FVector& Location) const
{
	return Spline->GetDistanceAlongSplineAtSplineInputKey(Spline->FindInputKeyClosestToWorldLocation(Location));
}

bool ATD_EnemyPath::OverlapsCorridor(const FVector& Location, float Radius) const
{
	const float Distance = FindClosestDistance(Location);
	FVector ToLocation = Location - GetFrameAt(Distance).Location;
	ToLocation.Z = 0.f;

	return ToLocation.Size() < GetHalfWidthAt(Distance) + Radius;
}

float ATD_EnemyPath::TrackDistance(const FVector& Location, float PreviousDistance) const
{
	static constexpr float MaxCorrectionPerStep = 300.f;

	const float Length = GetLength();
	float Distance = PreviousDistance;

	// Slide along the path by how far the location is ahead of or behind this point.
	// Two steps are enough because followers only move a little each frame.
	for (int32 Step = 0; Step < 2; ++Step)
	{
		const FTD_PathFrame Frame = GetFrameAt(Distance);
		const float Correction = FVector::DotProduct(Location - Frame.Location, Frame.Forward);
		Distance = FMath::Clamp(Distance + FMath::Clamp(Correction, -MaxCorrectionPerStep, MaxCorrectionPerStep), 0.f, Length);
	}

	return Distance;
}
