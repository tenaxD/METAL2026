#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TD_Core.generated.h"

class UStaticMeshComponent;

/** The factory core the enemies attack. Parent class for BP_TD_Core. */
UCLASS()
class METAL2026_API ATD_Core : public AActor
{
	GENERATED_BODY()

public:
	ATD_Core();

	/** Applies damage, updates the HUD and ends the game when health reaches 0. */
	UFUNCTION(BlueprintCallable, Category = "TD|Core")
	void TakeCoreDamage(float DamageAmount);

	UFUNCTION(BlueprintPure, Category = "TD|Core")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "TD|Core")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "TD|Core")
	bool IsCoreDestroyed() const { return bIsDestroyed; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CoreMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Core", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Core")
	float CurrentHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Core")
	bool bIsDestroyed = false;
};
