#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TD_Types.h"
#include "TD_TurretBase.generated.h"

class ATD_EnemyBase;
class UMaterialInterface;
class USphereComponent;
class UStaticMeshComponent;

/** A player-built turret that shoots elemental damage at enemies in range. Parent class for BP_TD_TurretBase. */
UCLASS()
class METAL2026_API ATD_TurretBase : public AActor
{
	GENERATED_BODY()

public:
	ATD_TurretBase();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "TD|Turret")
	void SetTurretElement(ETD_Element NewElement);

	UFUNCTION(BlueprintPure, Category = "TD|Turret")
	ETD_Element GetTurretElement() const { return TurretElement; }

	UFUNCTION(BlueprintPure, Category = "TD|Turret")
	int32 GetCost() const { return Cost; }

	UFUNCTION(BlueprintCallable, Category = "TD|Turret")
	void FireAtTarget();

	/** Colors the barrel by element. Override in Blueprint for custom visuals. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "TD|Turret")
	void SetupTurretVisual();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnDetectionBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDetectionEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Picks a living enemy that is currently inside the detection sphere, if any. */
	void AcquireTarget();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SwivelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BarrelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> DetectionSphere;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Turret")
	ETD_Element TurretElement = ETD_Element::Fire;

	/** Detection radius; drives the DetectionSphere size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Turret", meta = (ClampMin = "0"))
	float FireRange = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Turret")
	float DamagePerShot = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Turret", meta = (ClampMin = "0.05"))
	float FireInterval = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Turret")
	int32 Cost = 50;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Visual")
	TMap<ETD_Element, TObjectPtr<UMaterialInterface>> ElementMaterials;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Turret")
	TObjectPtr<ATD_EnemyBase> CurrentTarget;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Turret")
	float TimeSinceLastShot = 0.f;
};
