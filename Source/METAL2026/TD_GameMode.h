#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TD_GameMode.generated.h"

class ATD_LevelManager;

/**
 * Tower-defense game mode. The wave logic lives in ATD_LevelManager; this class
 * finds the one placed in the level (or spawns one) and exposes it.
 * Parent class for BP_TD_GameMode.
 */
UCLASS()
class METAL2026_API ATD_GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATD_GameMode();

	virtual void StartPlay() override;

	UFUNCTION(BlueprintPure, Category = "TD|GameMode")
	ATD_LevelManager* GetLevelManager() const { return LevelManager; }

	UFUNCTION(BlueprintCallable, Category = "TD|GameMode")
	void StartWaveEarly();

protected:
	/** Spawned at StartPlay if the level has no level manager placed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "TD|GameMode")
	TSubclassOf<ATD_LevelManager> LevelManagerClass;

	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "TD|GameMode")
	TObjectPtr<ATD_LevelManager> LevelManager;
};
