#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TD_Types.h"
#include "TD_LevelManager.generated.h"

class ATD_Core;
class ATD_PlayerCharacter;
class ATD_Spawner;
class UTD_HUDWidget;

/**
 * Runs the tower-defense loop: prep phase -> wave -> wave cleared -> prep phase,
 * until the core is destroyed. Parent class for BP_TD_LevelManager.
 *
 * Place one in the level, or let ATD_GameMode spawn one.
 */
UCLASS()
class METAL2026_API ATD_LevelManager : public AActor
{
	GENERATED_BODY()

public:
	ATD_LevelManager();

	virtual void Tick(float DeltaSeconds) override;

	/** Returns the active level manager (via ATD_GameMode, else the first one in the world). */
	UFUNCTION(BlueprintPure, Category = "TD|Level", meta = (WorldContext = "WorldContextObject"))
	static ATD_LevelManager* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "TD|Level")
	void StartPrepPhase();

	UFUNCTION(BlueprintCallable, Category = "TD|Level")
	void StartNextWave();

	/** Skips the rest of the prep timer. Does nothing outside the prep phase. */
	UFUNCTION(BlueprintCallable, Category = "TD|Level")
	void StartWaveEarly();

	/** Call once for every enemy that leaves the wave (killed or reached the core). */
	UFUNCTION(BlueprintCallable, Category = "TD|Level")
	void OnEnemyDefeated(int32 Bounty);

	UFUNCTION(BlueprintCallable, Category = "TD|Level")
	void OnCoreDestroyed();

	/** Pushes the current wave and core state to the HUD (e.g. right after it is created). */
	UFUNCTION(BlueprintCallable, Category = "TD|Level")
	void RefreshHUD();

	UFUNCTION(BlueprintPure, Category = "TD|Level")
	bool IsGameActive() const { return bGameActive; }

	UFUNCTION(BlueprintPure, Category = "TD|Level")
	bool IsInPrepPhase() const { return bInPrepPhase; }

	UFUNCTION(BlueprintPure, Category = "TD|Level")
	int32 GetCurrentWave() const { return CurrentWave; }

protected:
	virtual void BeginPlay() override;

	void GatherSpawners();
	ATD_PlayerCharacter* GetPlayerChar() const;
	UTD_HUDWidget* GetHUD() const;
	void ShowPrepPhaseOnHUD(UTD_HUDWidget* HUD) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	/** Length of the preparation phase between waves, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Level", meta = (ClampMin = "0"))
	float PrepDuration = 180.f;

	/** Each spawner sends BaseEnemiesPerSpawner + wave number enemies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Level", meta = (ClampMin = "0"))
	int32 BaseEnemiesPerSpawner = 2;

	/** Coins awarded when a wave is cleared. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TD|Level")
	int32 WaveClearBonus = 50;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	bool bGameActive = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	bool bInPrepPhase = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	int32 CurrentWave = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	float PrepTimerRemaining = 180.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	int32 EnemiesAlive = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	int32 EnemiesToSpawnThisWave = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	ETD_Element NextWaveElement = ETD_Element::Fire;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	ETD_Element CurrentWaveElement = ETD_Element::Fire;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	TArray<TObjectPtr<ATD_Spawner>> Spawners;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|Level")
	TObjectPtr<ATD_Core> FactoryCore;
};
