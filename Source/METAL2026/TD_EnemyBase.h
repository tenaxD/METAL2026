#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TD_Types.h"
#include "TD_EnemyBase.generated.h"

class ATD_Core;
class ATD_EnemyPath;
class UMaterialInterface;
class UStaticMeshComponent;
class UTD_PathFollowerComponent;

/**
 * An enemy that walks to the core and damages it. Parent class for BP_TD_EnemyBase.
 * This class is the body and stats. What it does is decided by the StateTree ST_TD_Enemy,
 * run by ATD_EnemyAIController: walk the path if it has one, otherwise go straight
 * for the core on the navmesh.
 */
UCLASS()
class METAL2026_API ATD_EnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	ATD_EnemyBase();

	/** Sets the path and lane to walk. Call this before the enemy is possessed, e.g. on a deferred spawn. */
	UFUNCTION(BlueprintCallable, Category = "TD|Enemy")
	void SetPath(ATD_EnemyPath* NewPath, float NewLaneOffset);

	UFUNCTION(BlueprintPure, Category = "TD|Enemy")
	ATD_EnemyPath* GetPath() const { return Path; }

	UFUNCTION(BlueprintPure, Category = "TD|Enemy")
	float GetLaneOffset() const { return LaneOffset; }

	UFUNCTION(BlueprintPure, Category = "TD|Enemy")
	UTD_PathFollowerComponent* GetPathFollower() const { return PathFollower; }

	/** The core to attack. Looked up the first time it's needed. */
	UFUNCTION(BlueprintCallable, Category = "TD|Enemy")
	ATD_Core* GetTargetCore();

	UFUNCTION(BlueprintPure, Category = "TD|Enemy")
	float GetCoreReachDistance() const { return CoreReachDistance; }

	/** Damages the core, reports the enemy as gone (0 bounty) and destroys it. */
	UFUNCTION(BlueprintCallable, Category = "TD|Enemy")
	void HandleReachedCore();

	/** Applies damage after element strengths/immunities. */
	UFUNCTION(BlueprintCallable, Category = "TD|Enemy")
	void TakeElementalDamage(float DamageAmount, ETD_Element DamageElement);

	/** Applies raw damage; kills the enemy and pays the bounty when health reaches 0. */
	UFUNCTION(BlueprintCallable, Category = "TD|Enemy")
	void ApplyCalculatedDamage(float DamageAmount);

	UFUNCTION(BlueprintCallable, Category = "TD|Enemy")
	void SetElementType(ETD_Element NewElement);

	UFUNCTION(BlueprintPure, Category = "TD|Enemy")
	ETD_Element GetElementType() const { return ElementType; }

	UFUNCTION(BlueprintPure, Category = "TD|Enemy")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "TD|Enemy")
	float GetCurrentHealth() const { return CurrentHealth; }

	/** Applies the element material to VisualMesh. Override in Blueprint for custom visuals. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "TD|Enemy")
	void SetupElementVisual();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> VisualMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTD_PathFollowerComponent> PathFollower;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Enemy")
	TObjectPtr<ATD_EnemyPath> Path;

	/** Sideways distance from the centre of the path that this enemy walks at. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Enemy")
	float LaneOffset = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Enemy")
	ETD_Element ElementType = ETD_Element::Fire;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Enemy", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Enemy")
	float CurrentHealth = 100.f;

	/** Damage dealt to the core when this enemy reaches it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Enemy")
	float AttackDamage = 10.f;

	/** Coins paid to the player when this enemy is killed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Enemy")
	int32 CoinReward = 25;

	/** Without a path: distance to the core at which the enemy counts as having reached it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Enemy")
	float CoreReachDistance = 180.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Visual")
	TMap<ETD_Element, TObjectPtr<UMaterialInterface>> ElementMaterials;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Enemy")
	bool bIsDead = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Enemy")
	TObjectPtr<ATD_Core> TargetCore;
};
