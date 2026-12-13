#include "TD_Core.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "TD_HUDWidget.h"
#include "TD_LevelManager.h"
#include "TD_PlayerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ATD_Core::ATD_Core()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalMat(TEXT("/Game/TowerDefense/Materials/M_TD_Metal.M_TD_Metal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CoreMat(TEXT("/Game/TowerDefense/Materials/M_TD_Core.M_TD_Core"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(Root);
	BaseMesh->SetRelativeScale3D(FVector(2.f, 2.f, 0.5f));
	BaseMesh->SetStaticMesh(CylinderMesh.Object);
	BaseMesh->SetMaterial(0, MetalMat.Object);

	CoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoreMesh"));
	CoreMesh->SetupAttachment(Root);
	CoreMesh->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	CoreMesh->SetRelativeScale3D(FVector(1.5f));
	CoreMesh->SetStaticMesh(SphereMesh.Object);
	CoreMesh->SetMaterial(0, CoreMat.Object);
}

void ATD_Core::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	bIsDestroyed = false;
}

void ATD_Core::TakeCoreDamage(float DamageAmount)
{
	if (bIsDestroyed)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.f, MaxHealth);

	if (UTD_HUDWidget* HUD = ATD_PlayerCharacter::GetLocalHUD(this))
	{
		HUD->UpdateCoreHealth(CurrentHealth, MaxHealth);
	}

	if (CurrentHealth <= 0.f)
	{
		bIsDestroyed = true;

		if (ATD_LevelManager* LevelManager = ATD_LevelManager::Get(this))
		{
			LevelManager->OnCoreDestroyed();
		}
	}
}
