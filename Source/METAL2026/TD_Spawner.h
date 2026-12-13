#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TD_Types.h"
#include "TD_Spawner.generated.h"

class ATD_EnemyBase;
class ATD_EnemyPath;
class UMaterialInterface;
class UStaticMeshComponent;

/** Spawns enemies in rows for a wave and shows the upcoming element on its beacon. Parent class for BP_TD_Spawner. */
UCLASS()
class METAL2026_API ATD_Spawner : public AActor
{
	GENERATED_BODY()

public:
	ATD_Spawner();

	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Sets the element and number of enemies for the next/current wave.
	 * Count 0 with bActive = true just shows the upcoming element on the beacon.
	 */
	UFUNCTION(BlueprintCallable, Category = "TD|Spawner")
	void ConfigureForWave(ETD_Element Element, int32 Count, bool bActive);

	/** Spawns one enemy at a random sideways offset of up to MaxLaneOffset. */
	UFUNCTION(BlueprintCallable, Category = "TD|Spawner")
	void SpawnOneEnemy();

	/** Colors the beacon orb. Override in Blueprint for custom visuals. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "TD|Spawner")
	void UpdateIndicatorVisual();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BasePad;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BeaconPillar;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BeaconOrb;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Spawner")
	FString SpawnerName = TEXT("North Gate");

	/** Enemy class to spawn. Set this to BP_TD_EnemyBase in the Blueprint defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Spawner")
	TSubclassOf<ATD_EnemyBase> EnemyClass;

	/** The path enemies from this spawner walk. Without one they go straight for the core on the navmesh. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "TD|Spawner")
	TObjectPtr<ATD_EnemyPath> Path;

	/** Seconds between enemies. Enemies come one after another, so this sets the gap between them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Spawner", meta = (ClampMin = "0.05"))
	float SpawnInterval = 0.7f;

	/** Each enemy walks up to this far left or right of the path's centre line, picked at random. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Spawner", meta = (ClampMin = "0"))
	float MaxLaneOffset = 120.f;

	/** Without a path, enemies spawn this far in front of the spawner... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Spawner")
	float SpawnForwardOffset = 200.f;

	/** ...and this far above it. With a path, enemies are placed standing on the path's road instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Spawner")
	float SpawnHeightOffset = 50.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Visual")
	TMap<ETD_Element, TObjectPtr<UMaterialInterface>> ElementMaterials;

	/** Beacon material when the spawner is inactive. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Visual")
	TObjectPtr<UMaterialInterface> InactiveMaterial;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Spawner")
	ETD_Element NextWaveElement = ETD_Element::Fire;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Spawner")
	bool bIsActiveThisWave = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Spawner")
	int32 EnemiesRemainingInSpawner = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Spawner")
	float TimeSinceLastSpawn = 0.f;

private:
	void SpawnEnemyInLane(float LaneOffset);
};
