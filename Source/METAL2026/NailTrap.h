#pragma once

#include "CoreMinimal.h"
#include "TrapBase.h"
#include "NailTrap.generated.h"

class UHealthComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * A strip of nails across the path. A ground enemy that touches it dies on the spot, and the
 * nails lose as much health as that enemy had. With MaxHealth equal to two enemies' health they
 * kill two enemies and break. If an enemy has more health than the nails have left, the nails
 * hurt it with what they have and break, and it walks on.
 * The strip is green at full health and turns red at DamagedHealthShare (after the first kill).
 */
UCLASS()
class METAL2026_API ANailTrap : public ATrapBase
{
	GENERATED_BODY()

public:
	ANailTrap();

	virtual void FitToPathWidth(float PathHalfWidth) override;

protected:
	virtual void BeginPlay() override;

	virtual void OnEnemyEntered_Implementation(ATD_EnemyBase* Enemy) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> NailsMesh;

	/** How much enemy health the nails can take before they break. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> Health;

	/** Color at full health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Trap|Visual")
	FLinearColor HealthyColor = FLinearColor(0.05f, 0.8f, 0.05f);

	/** Color once the nails are worn down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Trap|Visual")
	FLinearColor DamagedColor = FLinearColor(0.9f, 0.03f, 0.03f);

	/** At or below this share of max health the nails turn DamagedColor. 0.5 = after the first of two enemies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Trap|Visual", meta = (ClampMin = "0", ClampMax = "1"))
	float DamagedHealthShare = 0.5f;

	/** Vector parameter on the mesh's material that receives the color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Trap|Visual")
	FName ColorParameterName = TEXT("Color");

private:
	UFUNCTION()
	void HandleHealthChanged(float NewHealth, float Delta);

	UFUNCTION()
	void HandleDied(AActor* DeadActor);

	void UpdateHealthColor();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> NailsMaterial;
};
