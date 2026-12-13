#include "TD_GameMode.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "TD_LevelManager.h"
#include "TD_PlayerCharacter.h"

ATD_GameMode::ATD_GameMode()
{
	DefaultPawnClass = ATD_PlayerCharacter::StaticClass();
	LevelManagerClass = ATD_LevelManager::StaticClass();
}

void ATD_GameMode::StartPlay()
{
	Super::StartPlay();

	if (TActorIterator<ATD_LevelManager> It(GetWorld()); It)
	{
		LevelManager = *It;
		return;
	}

	if (LevelManagerClass)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		LevelManager = GetWorld()->SpawnActor<ATD_LevelManager>(LevelManagerClass, FTransform::Identity, Params);
	}
}

void ATD_GameMode::StartWaveEarly()
{
	if (LevelManager)
	{
		LevelManager->StartWaveEarly();
	}
}
