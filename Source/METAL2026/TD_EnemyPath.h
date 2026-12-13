#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TD_EnemyPath.generated.h"

class UMaterialInterface;
class USplineComponent;
class UStaticMesh;

/** A point on a path. Forward and Right are flattened to the ground plane. */
struct FTD_PathFrame
{
	FVector Location = FVector::ZeroVector;
	FVector Forward = FVector::ForwardVector;
	FVector Right = FVector::RightVector;
};

/**
 * A corridor that ground enemies walk along, from a spawner to the core.
 * The spline is the centre line. Scale Y on a spline point widens or narrows the corridor there.
 * A road mesh is bent along the spline, as wide as the corridor, with its top surface at the
 * spline's height: enemies walk on it. Place the spline where the walking surface should be.
 */
UCLASS()
class METAL2026_API ATD_EnemyPath : public AActor
{
	GENERATED_BODY()

public:
	ATD_EnemyPath();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintPure, Category = "TD|Path")
	float GetLength() const;

	/** Half the corridor width at a distance along the path. */
	UFUNCTION(BlueprintPure, Category = "TD|Path")
	float GetHalfWidthAt(float Distance) const;

	/** Distance from the end of the path at which an enemy counts as having arrived. */
	float GetEndReachDistance() const { return EndReachDistance; }

	FTD_PathFrame GetFrameAt(float Distance) const;

	/** Searches the whole path. Use once to find where a follower starts. */
	float FindClosestDistance(const FVector& Location) const;

	/**
	 * Searches only near PreviousDistance, so a path that crosses itself can't
	 * make a follower jump to the other strand.
	 */
	float TrackDistance(const FVector& Location, float PreviousDistance) const;

	/**
	 * True if a circle of this radius at Location, seen from above, would overlap the walking corridor.
	 * Uses the spline and width, not the road mesh, so it works even without a road.
	 */
	UFUNCTION(BlueprintPure, Category = "TD|Path")
	bool OverlapsCorridor(const FVector& Location, float Radius) const;

protected:
	/** Replaces the road pieces with new ones that match the current spline and width. */
	void RebuildRoad();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USplineComponent> Spline;

	/** Half the corridor width where the spline point's Scale Y is 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "0"))
	float PathHalfWidth = 300.f;

	/** Distance from the end of the path at which an enemy counts as having arrived. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Path", meta = (ClampMin = "0"))
	float EndReachDistance = 200.f;

	/**
	 * Mesh bent along the path to show where enemies walk. Its X axis runs along the path. It is
	 * stretched to the corridor width and RoadThickness. Leave empty for no road.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Road")
	TObjectPtr<UStaticMesh> RoadMesh;

	/** Leave empty to keep the mesh's own material. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Road")
	TObjectPtr<UMaterialInterface> RoadMaterial;

	/** How far the road reaches down from the walking surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Road", meta = (ClampMin = "1"))
	float RoadThickness = 20.f;

	/** Length of each road piece. Shorter pieces follow tight bends more smoothly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Road", meta = (ClampMin = "10"))
	float RoadPieceLength = 200.f;
};
