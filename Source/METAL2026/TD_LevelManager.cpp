#include "TD_LevelManager.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TD_Core.h"
#include "TD_GameMode.h"
#include "TD_HUDWidget.h"
#include "TD_PlayerCharacter.h"
#include "TD_Spawner.h"

ATD_LevelManager::ATD_LevelManager()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

ATD_LevelManager* ATD_LevelManager::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return nullptr;
	}

	if (const ATD_GameMode* GameMode = World->GetAuthGameMode<ATD_GameMode>())
	{
		if (ATD_LevelManager* LevelManager = GameMode->GetLevelManager())
		{
			return LevelManager;
		}
	}

	TActorIterator<ATD_LevelManager> It(World);
	return It ? *It : nullptr;
}

void ATD_LevelManager::BeginPlay()
{
	Super::BeginPlay();

	FactoryCore = Cast<ATD_Core>(UGameplayStatics::GetActorOfClass(this, ATD_Core::StaticClass()));
	GatherSpawners();

	StartPrepPhase();
}

void ATD_LevelManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bGameActive || !bInPrepPhase)
	{
		return;
	}

	PrepTimerRemaining -= DeltaSeconds;
	if (PrepTimerRemaining <= 0.f)
	{
		StartNextWave();
	}
}

void ATD_LevelManager::GatherSpawners()
{
	Spawners.Reset();
	for (TActorIterator<ATD_Spawner> It(GetWorld()); It; ++It)
	{
		Spawners.Add(*It);
	}
}

ATD_PlayerCharacter* ATD_LevelManager::GetPlayerChar() const
{
	return Cast<ATD_PlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

UTD_HUDWidget* ATD_LevelManager::GetHUD() const
{
	const ATD_PlayerCharacter* Player = GetPlayerChar();
	return Player ? Player->GetHUDWidget() : nullptr;
}

void ATD_LevelManager::ShowPrepPhaseOnHUD(UTD_HUDWidget* HUD) const
{
	HUD->UpdateWaveDisplay(TEXT("PREPARATION PHASE - BUILD DEFENSES"), TEXT("Press G to start wave early"));
}

void ATD_LevelManager::StartPrepPhase()
{
	bInPrepPhase = true;
	PrepTimerRemaining = PrepDuration;

	if (UTD_HUDWidget* HUD = GetHUD())
	{
		ShowPrepPhaseOnHUD(HUD);

		const int32 Seconds = FMath::RoundToInt(PrepDuration);
		const FString Duration = (Seconds % 60 == 0)
			? FString::Printf(TEXT("%d MINUTES"), Seconds / 60)
			: FString::Printf(TEXT("%d SECONDS"), Seconds);
		HUD->ShowAlert(FString::Printf(TEXT("PREP PHASE - %s TO BUILD DEFENSES"), *Duration));
	}

	// Light up the beacons with the element of the upcoming wave.
	NextWaveElement = TD::GetElementForWave(CurrentWave + 1);
	for (ATD_Spawner* Spawner : Spawners)
	{
		if (IsValid(Spawner))
		{
			Spawner->ConfigureForWave(NextWaveElement, 0, true);
		}
	}
}

void ATD_LevelManager::StartWaveEarly()
{
	if (bInPrepPhase && bGameActive)
	{
		StartNextWave();
	}
}

void ATD_LevelManager::StartNextWave()
{
	Spawners.RemoveAll([](const TObjectPtr<ATD_Spawner>& Spawner) { return !IsValid(Spawner); });
	if (Spawners.IsEmpty())
	{
		GatherSpawners();
	}

	bInPrepPhase = false;
	++CurrentWave;

	const int32 PerSpawner = BaseEnemiesPerSpawner + CurrentWave;
	EnemiesToSpawnThisWave = PerSpawner * Spawners.Num();
	EnemiesAlive = EnemiesToSpawnThisWave;
	CurrentWaveElement = TD::GetElementForWave(CurrentWave);

	if (EnemiesToSpawnThisWave <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: wave %d has no enemies to spawn (no ATD_Spawner in the level?)."), *GetName(), CurrentWave);
		StartPrepPhase();
		return;
	}

	for (ATD_Spawner* Spawner : Spawners)
	{
		Spawner->ConfigureForWave(CurrentWaveElement, PerSpawner, true);
	}

	if (UTD_HUDWidget* HUD = GetHUD())
	{
		HUD->UpdateWaveDisplay(TEXT("WAVE ACTIVE - DEFEND THE CORE"), TEXT("Eliminate all invading enemies!"));
		HUD->ShowAlert(TEXT("WAVE INCOMING - DEFEND THE CORE!"));
	}
}

void ATD_LevelManager::OnEnemyDefeated(int32 Bounty)
{
	EnemiesAlive = FMath::Max(0, EnemiesAlive - 1);

	ATD_PlayerCharacter* Player = GetPlayerChar();
	if (Player && Bounty != 0)
	{
		Player->AddCoins(Bounty);
	}

	if (EnemiesAlive > 0 || bInPrepPhase || !bGameActive)
	{
		return;
	}

	// Wave cleared.
	if (Player)
	{
		Player->AddCoins(WaveClearBonus);
		if (UTD_HUDWidget* HUD = Player->GetHUDWidget())
		{
			HUD->ShowAlert(FString::Printf(TEXT("WAVE CLEARED! BONUS +%d COINS"), WaveClearBonus));
		}
	}

	StartPrepPhase();
}

void ATD_LevelManager::OnCoreDestroyed()
{
	bGameActive = false;

	if (UTD_HUDWidget* HUD = GetHUD())
	{
		HUD->ShowAlert(TEXT("GAME OVER - THE FACTORY CORE WAS DESTROYED!"));
		HUD->UpdateWaveDisplay(TEXT("GAME OVER"), TEXT("The factory core has fallen."));
	}
}

void ATD_LevelManager::RefreshHUD()
{
	UTD_HUDWidget* HUD = GetHUD();
	if (!HUD)
	{
		return;
	}

	if (IsValid(FactoryCore))
	{
		HUD->UpdateCoreHealth(FactoryCore->GetCurrentHealth(), FactoryCore->GetMaxHealth());
	}

	if (!bGameActive)
	{
		HUD->UpdateWaveDisplay(TEXT("GAME OVER"), TEXT("The factory core has fallen."));
	}
	else if (bInPrepPhase)
	{
		ShowPrepPhaseOnHUD(HUD);
	}
	else
	{
		HUD->UpdateWaveDisplay(TEXT("WAVE ACTIVE - DEFEND THE CORE"), TEXT("Eliminate all invading enemies!"));
	}
}
