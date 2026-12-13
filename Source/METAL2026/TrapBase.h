#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrapBase.generated.h"

class ATD_EnemyBase;
class UBoxComponent;

/**
 * Base class for everything the player places on the enemy path (spikes, walls, slowing puddles...).
 * Only holds what every trap shares: a trigger area that tracks enemies inside it, a cost and
 * which kinds of enemies it reacts to. Health is not here: traps that can be destroyed add a
 * UHealthComponent themselves.
 */
UCLASS(Abstract)
class METAL2026_API ATrapBase : public AActor
{
	GENERATED_BODY()

public:
	ATrapBase();

	UFUNCTION(BlueprintPure, Category = "TD|Trap")
	int32 GetCost() const { return Cost; }

	/** Living enemies that are inside the trigger area and pass the target filter. */
	UFUNCTION(BlueprintCallable, Category = "TD|Trap")
	TArray<ATD_EnemyBase*> GetEnemiesInside() const;

	/** True if this trap reacts to the given enemy (alive, and ground/flying filter matches). */
	UFUNCTION(BlueprintPure, Category = "TD|Trap")
	bool CanAffect(const ATD_EnemyBase* Enemy) const;

	UFUNCTION(BlueprintPure, Category = "TD|Trap")
	bool SpansPathWidth() const { return bSpanPathWidth; }

	/**
	 * Stretches the trap sideways (its local Y axis) to cover a path of this half width.
	 * Called from OnConstruction when bSpanPathWidth is set.
	 * The base version resizes TriggerArea. Override to also resize meshes.
	 */
	virtual void FitToPathWidth(float PathHalfWidth);

	/** With bSpanPathWidth, fits the trap to the width of the path it stands on. */
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

	/** Called when an enemy this trap can affect enters the trigger area. */
	UFUNCTION(BlueprintNativeEvent, Category = "TD|Trap")
	void OnEnemyEntered(ATD_EnemyBase* Enemy);
	virtual void OnEnemyEntered_Implementation(ATD_EnemyBase* Enemy) {}

	/** Called when a tracked enemy leaves the trigger area (or is destroyed inside it). */
	UFUNCTION(BlueprintNativeEvent, Category = "TD|Trap")
	void OnEnemyExited(ATD_EnemyBase* Enemy);
	virtual void OnEnemyExited_Implementation(ATD_EnemyBase* Enemy) {}

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	/** Area in which enemies are affected. Resize it per trap in the Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> TriggerArea;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Trap", meta = (ClampMin = "0"))
	int32 Cost = 25;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Trap")
	bool bAffectsGroundEnemies = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Trap")
	bool bAffectsFlyingEnemies = false;

	/** If set, the trap is built across the whole path so no lane can walk past it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Trap")
	bool bSpanPathWidth = true;

private:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void HandleEnemyEntered(AActor* OtherActor);

	/** Enemies currently inside that OnEnemyEntered was called for. */
	TArray<TWeakObjectPtr<ATD_EnemyBase>> TrackedEnemies;
};
