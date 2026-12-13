#include "TD_PlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NailTrap.h"
#include "TD_EnemyPath.h"
#include "TD_HUDWidget.h"
#include "TD_LevelManager.h"
#include "TD_TurretBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	template <typename T>
	T* FindInputAsset(const TCHAR* Path)
	{
		ConstructorHelpers::FObjectFinder<T> Finder(Path);
		return Finder.Object;
	}
}

ATD_PlayerCharacter::ATD_PlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	bUseControllerRotationYaw = true;

	FPSCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FPSCamera"));
	FPSCamera->SetupAttachment(GetCapsuleComponent());
	FPSCamera->SetRelativeLocation(FVector(0.f, 0.f, 65.f));
	FPSCamera->bUsePawnControlRotation = true;
	FPSCamera->SetFieldOfView(90.f);

	// Default input assets (the same ones BP_TD_PlayerCharacter used). Can be overridden in the Blueprint.
	DefaultMappingContext = FindInputAsset<UInputMappingContext>(TEXT("/Game/ThirdPersonKit/Blueprints/InputGASP/IMC_Sandbox.IMC_Sandbox"));
	MoveAction = FindInputAsset<UInputAction>(TEXT("/Game/ThirdPersonKit/Blueprints/InputGASP/IA_Move.IA_Move"));
	LookAction = FindInputAsset<UInputAction>(TEXT("/Game/ThirdPersonKit/Blueprints/InputGASP/IA_Look.IA_Look"));
	JumpAction = FindInputAsset<UInputAction>(TEXT("/Game/ThirdPersonKit/Blueprints/InputGASP/IA_Jump.IA_Jump"));
	BuildAction = FindInputAsset<UInputAction>(TEXT("/Game/TowerDefense/Input/IA_TD_Build.IA_TD_Build"));
	StartWaveAction = FindInputAsset<UInputAction>(TEXT("/Game/TowerDefense/Input/IA_TD_StartWave.IA_TD_StartWave"));

	TurretClass = ATD_TurretBase::StaticClass();
	TrapClass = ANailTrap::StaticClass();
}

UTD_HUDWidget* ATD_PlayerCharacter::GetLocalHUD(const UObject* WorldContextObject)
{
	const ATD_PlayerCharacter* Player = Cast<ATD_PlayerCharacter>(UGameplayStatics::GetPlayerPawn(WorldContextObject, 0));
	return Player ? Player->GetHUDWidget() : nullptr;
}

void ATD_PlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	CreateHUD();
}

void ATD_PlayerCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	AddInputMappingContext();

	// If we were possessed after BeginPlay, the HUD could not be created yet.
	if (HasActorBegunPlay())
	{
		CreateHUD();
	}
}

void ATD_PlayerCharacter::AddInputMappingContext()
{
	const APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC || !DefaultMappingContext)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}
}

void ATD_PlayerCharacter::CreateHUD()
{
	APlayerController* PC = Cast<APlayerController>(Controller);
	if (HUDWidget || !PC || !PC->IsLocalController())
	{
		return;
	}

	PC->SetInputMode(FInputModeGameOnly());

	if (!HUDWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: HUDWidgetClass is not set, no HUD will be shown."), *GetName());
		return;
	}

	HUDWidget = CreateWidget<UTD_HUDWidget>(PC, HUDWidgetClass);
	if (!HUDWidget)
	{
		return;
	}

	HUDWidget->AddToViewport();
	HUDWidget->UpdateCoins(Coins);
	HUDWidget->UpdateWeapon(TD::GetWeaponDisplayName(CurrentWeaponElement));

	if (ATD_LevelManager* LevelManager = ATD_LevelManager::Get(this))
	{
		LevelManager->RefreshHUD();
	}
}

void ATD_PlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogTemp, Error, TEXT("%s: Enhanced Input component not found; input will not work."), *GetName());
		return;
	}

	auto Bind = [Input, this](UInputAction* Action, ETriggerEvent Event, auto Func)
	{
		if (Action)
		{
			Input->BindAction(Action, Event, this, Func);
		}
	};

	Bind(MoveAction, ETriggerEvent::Triggered, &ATD_PlayerCharacter::Move);
	Bind(LookAction, ETriggerEvent::Triggered, &ATD_PlayerCharacter::Look);
	Bind(JumpAction, ETriggerEvent::Started, &ACharacter::Jump);
	Bind(JumpAction, ETriggerEvent::Completed, &ACharacter::StopJumping);
	Bind(BuildAction, ETriggerEvent::Started, &ATD_PlayerCharacter::BeginBuildPreview);
	Bind(BuildAction, ETriggerEvent::Triggered, &ATD_PlayerCharacter::UpdateBuildPreview);
	Bind(BuildAction, ETriggerEvent::Completed, &ATD_PlayerCharacter::ConfirmBuild);
	Bind(StartWaveAction, ETriggerEvent::Started, &ATD_PlayerCharacter::TriggerStartWave);
}

void ATD_PlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotator YawRotation(0.f, GetControlRotation().Yaw, 0.f);
	const FRotationMatrix YawMatrix(YawRotation);

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void ATD_PlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();

	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ATD_PlayerCharacter::AddCoins(int32 Amount)
{
	Coins += Amount;

	if (HUDWidget)
	{
		HUDWidget->UpdateCoins(Coins);
	}
}

void ATD_PlayerCharacter::SwitchWeapon(ETD_Element NewElement)
{
	CurrentWeaponElement = NewElement;

	const FString WeaponName = TD::GetWeaponDisplayName(NewElement);
	if (HUDWidget && !WeaponName.IsEmpty())
	{
		HUDWidget->UpdateWeapon(WeaponName);
	}
}

bool ATD_PlayerCharacter::FindBuildPlacement(FBuildPlacement& Out) const
{
	Out = FBuildPlacement();

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// Trace down onto the ground in front of the camera.
	const FVector Target = FPSCamera->GetComponentLocation() + FPSCamera->GetForwardVector() * BuildDistance;
	const FVector TraceStart = Target + FVector(0.f, 0.f, 200.f);
	const FVector TraceEnd = Target - FVector(0.f, 0.f, 1000.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(TD_BuildTurret), false, this);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params))
	{
		return false;
	}

	Out.Transform = FTransform(Hit.Location);

	// On the path traps are built, next to it turrets. Enemies must always have a way through,
	// so turrets can't go on or partly over a path, and traps must lie fully on it.
	const ATD_EnemyPath* TrapPath = nullptr;
	for (TActorIterator<ATD_EnemyPath> It(World); It; ++It)
	{
		if (It->OverlapsCorridor(Hit.Location, 0.f))
		{
			TrapPath = *It;
			break;
		}
	}

	if (TrapPath)
	{
		Out.bIsTrap = true;

		const float Distance = TrapPath->FindClosestDistance(Hit.Location);
		Out.HalfExtent = TrapPath->GetHalfWidthAt(Distance);

		if (!TrapClass)
		{
			return true;
		}

		// A trap spanning the path goes on its centre line, turned to lie across it. Its width is
		// fitted to the path in ATrapBase::OnConstruction. Other traps go where the player aimed.
		const ATrapBase* TrapDefaults = TrapClass->GetDefaultObject<ATrapBase>();
		if (TrapDefaults->SpansPathWidth())
		{
			const FTD_PathFrame Frame = TrapPath->GetFrameAt(Distance);
			Out.Transform = FTransform(Frame.Forward.Rotation(), Frame.Location);
		}

		const int32 TrapCost = TrapDefaults->GetCost();
		Out.bCanBuild = Coins >= TrapCost;
		if (!Out.bCanBuild)
		{
			Out.FailReason = FString::Printf(TEXT("Not enough coins for Trap! Need %d."), TrapCost);
		}
		return true;
	}

	Out.HalfExtent = TurretFootprintRadius;

	for (TActorIterator<ATD_EnemyPath> It(World); It; ++It)
	{
		if (It->OverlapsCorridor(Hit.Location, TurretFootprintRadius))
		{
			Out.FailReason = TEXT("Too close to the path edge to build here!");
			return true;
		}
	}

	if (Coins < TurretCost)
	{
		Out.FailReason = FString::Printf(TEXT("Not enough coins for Turret! Need %d."), TurretCost);
		return true;
	}

	Out.bCanBuild = TurretClass != nullptr;
	return true;
}

void ATD_PlayerCharacter::BuildTurret()
{
	FBuildPlacement Placement;
	if (!FindBuildPlacement(Placement))
	{
		return;
	}

	if (!Placement.bCanBuild)
	{
		if (!Placement.FailReason.IsEmpty())
		{
			UKismetSystemLibrary::PrintString(this, Placement.FailReason, true, true, FLinearColor::Red);
		}
		return;
	}

	if (Placement.bIsTrap)
	{
		SpawnTrap(Placement.Transform);
		return;
	}

	ATD_TurretBase* Turret = GetWorld()->SpawnActorDeferred<ATD_TurretBase>(
		TurretClass, Placement.Transform, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Turret)
	{
		return;
	}

	Turret->SetTurretElement(CurrentWeaponElement);
	Turret->FinishSpawning(Placement.Transform);

	AddCoins(-TurretCost);
	UKismetSystemLibrary::PrintString(this, TEXT("Turret Placed!"));
}

void ATD_PlayerCharacter::SpawnTrap(const FTransform& SpawnTransform)
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (!GetWorld()->SpawnActor<ATrapBase>(TrapClass, SpawnTransform, SpawnParams))
	{
		return;
	}

	AddCoins(-TrapClass->GetDefaultObject<ATrapBase>()->GetCost());
	UKismetSystemLibrary::PrintString(this, TEXT("Trap Placed!"));
}

void ATD_PlayerCharacter::BeginBuildPreview()
{
	OnBuildPreviewStarted();
}

void ATD_PlayerCharacter::UpdateBuildPreview()
{
	FBuildPlacement Placement;
	if (!FindBuildPlacement(Placement))
	{
		OnBuildPreviewEnded();
		return;
	}

	OnBuildPreviewUpdated(Placement.Transform.GetLocation(), Placement.Transform.Rotator(),
		Placement.bIsTrap, Placement.bCanBuild, Placement.HalfExtent);
}

void ATD_PlayerCharacter::ConfirmBuild()
{
	OnBuildPreviewEnded();
	BuildTurret();
}

void ATD_PlayerCharacter::TriggerStartWave()
{
	if (ATD_LevelManager* LevelManager = ATD_LevelManager::Get(this))
	{
		LevelManager->StartWaveEarly();
	}

	UKismetSystemLibrary::PrintString(this, TEXT("Starting wave early!"));
}
