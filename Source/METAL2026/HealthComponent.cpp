#include "HealthComponent.h"

// Sets default values for this component's properties
UHealthComponent::UHealthComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}


void UHealthComponent::ApplyDamage(float Amount)
{
	if (Amount <= 0.f || IsDead()) return;

	const float Old = Health;
	Health = FMath::Clamp(Health - Amount, 0.0f, MaxHealth);
	OnHealthChanged.Broadcast(Health, Health - Old);

	if (IsDead()) {
		OnDied.Broadcast(GetOwner());
	}
}

// Called when the game starts
void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
}

