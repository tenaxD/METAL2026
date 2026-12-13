#include "NailTrap.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HealthComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TD_EnemyBase.h"
#include "TD_Types.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogTDNailTrap, Log, All);

ANailTrap::ANailTrap()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	// Has a "Color" vector parameter, used for the health color.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ColorMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// Placeholder strip lying across the road. Replace the mesh in the Blueprint with real nails;
	// keep a material with a ColorParameterName vector parameter to show the health color.
	NailsMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NailsMesh"));
	NailsMesh->SetupAttachment(Root);
	NailsMesh->SetStaticMesh(CubeMesh.Object);
	NailsMesh->SetMaterial(0, ColorMat.Object);
	NailsMesh->SetRelativeScale3D(FVector(0.3f, 1.5f, 0.1f));
	NailsMesh->SetRelativeLocation(FVector(0.f, 0.f, 5.f));
	// Enemies walk onto the nails, so the mesh must not block or be traced.
	NailsMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Same depth as the strip (30 units), so enemies die when they actually touch it.
	TriggerArea->SetBoxExtent(FVector(15.f, 75.f, 50.f));

	// Two enemies' worth of health (ATD_EnemyBase default MaxHealth is 100).
	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 200.f;

	Cost = 25;
	bAffectsGroundEnemies = true;
	bAffectsFlyingEnemies = false;
}

void ANailTrap::FitToPathWidth(float PathHalfWidth)
{
	Super::FitToPathWidth(PathHalfWidth);

	// The cube mesh is 100 units across, so scale Y covers the full path width.
	FVector Scale = NailsMesh->GetRelativeScale3D();
	Scale.Y = PathHalfWidth * 2.f / 100.f;
	NailsMesh->SetRelativeScale3D(Scale);
}

void ANailTrap::BeginPlay()
{
	NailsMaterial = NailsMesh->CreateAndSetMaterialInstanceDynamic(0);

	// Bind before Super: Super::BeginPlay may already report enemies standing on the trap.
	Health->OnHealthChanged.AddDynamic(this, &ANailTrap::HandleHealthChanged);
	Health->OnDied.AddDynamic(this, &ANailTrap::HandleDied);

	Super::BeginPlay();

	UpdateHealthColor();
}

void ANailTrap::OnEnemyEntered_Implementation(ATD_EnemyBase* Enemy)
{
	if (Health->IsDead())
	{
		return;
	}

	// The nails take as much health as the enemy has left, so they kill it on the spot and lose
	// that much themselves. If they have less left than the enemy, they spend it all and break,
	// and the hurt enemy walks on.
	const FString EnemyName = Enemy->GetName();
	const float EnemyHealth = Enemy->GetCurrentHealth();
	const float Damage = FMath::Min(EnemyHealth, Health->GetHealth());

	Enemy->ApplyCalculatedDamage(Damage);
	const bool bKilled = Damage >= EnemyHealth;

	UE_LOG(LogTDNailTrap, Log, TEXT("%s: %s %s, nails at %.0f/%.0f."), *GetName(), bKilled ? TEXT("killed") : TEXT("hurt"),
		*EnemyName, Health->GetHealth() - Damage, Health->MaxHealth);

	// Last: this can break the nails and destroy the trap.
	Health->ApplyDamage(Damage);
}

void ANailTrap::HandleHealthChanged(float NewHealth, float Delta)
{
	UpdateHealthColor();
}

void ANailTrap::UpdateHealthColor()
{
	if (!NailsMaterial || Health->MaxHealth <= 0.f)
	{
		return;
	}

	const bool bDamaged = Health->GetHealth() <= Health->MaxHealth * DamagedHealthShare;
	NailsMaterial->SetVectorParameterValue(ColorParameterName, bDamaged ? DamagedColor : HealthyColor);
}

void ANailTrap::HandleDied(AActor* DeadActor)
{
	UE_LOG(LogTDNailTrap, Log, TEXT("%s: nails broke."), *GetName());
	Destroy();
}
