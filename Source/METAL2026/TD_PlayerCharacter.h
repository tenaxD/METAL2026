#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TD_Types.h"
#include "TD_PlayerCharacter.generated.h"

class ATD_TurretBase;
class ATrapBase;
class ATD_EnemyPath;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UTD_HUDWidget;
struct FInputActionValue;

/**
 * First-person player: turret and trap building, coins and wave control. Parent class for BP_TD_PlayerCharacter.
 * Shooting is done by the weapon the Blueprint holds. CurrentWeaponElement is the element of that weapon,
 * set with SwitchWeapon, and decides the element of the turrets the player builds.
 */
UCLASS()
class METAL2026_API ATD_PlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATD_PlayerCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	/** HUD of the local player 0, if it is a TD player with a HUD. */
	UFUNCTION(BlueprintPure, Category = "TD|Player", meta = (WorldContext = "WorldContextObject"))
	static UTD_HUDWidget* GetLocalHUD(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "TD|Player")
	UTD_HUDWidget* GetHUDWidget() const { return HUDWidget; }

	UFUNCTION(BlueprintPure, Category = "TD|Player")
	int32 GetCoins() const { return Coins; }

	UFUNCTION(BlueprintCallable, Category = "TD|Player")
	void AddCoins(int32 Amount);

	/** Sets the element of the held weapon: shown on the HUD and given to turrets built from now on. */
	UFUNCTION(BlueprintCallable, Category = "TD|Player")
	void SwitchWeapon(ETD_Element NewElement);

	UFUNCTION(BlueprintCallable, Category = "TD|Player")
	void BuildTurret();

	UFUNCTION(BlueprintCallable, Category = "TD|Player")
	void TriggerStartWave();

protected:
	virtual void BeginPlay() override;

	void CreateHUD();
	void AddInputMappingContext();

	struct FBuildPlacement
	{
		FTransform Transform;
		float HalfExtent = 0.f;
		bool bIsTrap = false;
		bool bCanBuild = false;
		FString FailReason;
	};

	/** Where a build would go now and whether it is allowed. False when the aim hits no ground. */
	bool FindBuildPlacement(FBuildPlacement& Out) const;

	void SpawnTrap(const FTransform& SpawnTransform);

	void BeginBuildPreview();
	void UpdateBuildPreview();
	void ConfirmBuild();

	UFUNCTION(BlueprintImplementableEvent, Category = "TD|Build")
	void OnBuildPreviewStarted();

	/** HalfExtent: turret footprint radius, or the path's half width for a trap. */
	UFUNCTION(BlueprintImplementableEvent, Category = "TD|Build")
	void OnBuildPreviewUpdated(FVector Location, FRotator Rotation, bool bIsTrap, bool bCanBuild, float HalfExtent);

	/** Also called while the aim hits no ground. */
	UFUNCTION(BlueprintImplementableEvent, Category = "TD|Build")
	void OnBuildPreviewEnded();

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FPSCamera;

	// --- Economy / weapon ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Player")
	int32 Coins = 250;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Player")
	ETD_Element CurrentWeaponElement = ETD_Element::Fire;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Player")
	int32 TurretCost = 50;

	/** Turret class to build. Set this to BP_TD_TurretBase in the Blueprint defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Player")
	TSubclassOf<ATD_TurretBase> TurretClass;

	/** Turrets are placed on the ground this far in front of the camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Player")
	float BuildDistance = 500.f;

	/** Half the width of a turret's base. A turret this close to an enemy path can't be built. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Player", meta = (ClampMin = "0"))
	float TurretFootprintRadius = 75.f;

	/** Trap built when the player aims at the enemy path. Its cost comes from the trap class. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Player")
	TSubclassOf<ATrapBase> TrapClass;

	// --- UI ---

	/** Widget to create as the HUD. Set this to WBP_TD_HUD in the Blueprint defaults. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|UI")
	TSubclassOf<UTD_HUDWidget> HUDWidgetClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "TD|UI")
	TObjectPtr<UTD_HUDWidget> HUDWidget;

	// --- Input ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Input")
	TObjectPtr<UInputAction> BuildAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|Input")
	TObjectPtr<UInputAction> StartWaveAction;
};
