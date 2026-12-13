#include "TD_Types.h"

#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

float TD::GetElementMultiplier(ETD_Element AttackElement, ETD_Element TargetElement)
{
	switch (AttackElement)
	{
	case ETD_Element::Fire:
		switch (TargetElement)
		{
		case ETD_Element::Fire:  return 0.f;
		case ETD_Element::Water: return 2.f;
		case ETD_Element::Stone: return 1.5f;
		default:                 return 1.f;
		}

	case ETD_Element::Water:
		switch (TargetElement)
		{
		case ETD_Element::Fire:  return 2.f;
		case ETD_Element::Water: return 0.f;
		case ETD_Element::Stone: return 1.5f;
		default:                 return 1.f;
		}

	case ETD_Element::Stone:
		return TargetElement == ETD_Element::Stone ? 0.f : 1.f;

	default:
		return 1.f;
	}
}

ETD_Element TD::GetElementForWave(int32 WaveNumber)
{
	switch (WaveNumber % 3)
	{
	case 1:  return ETD_Element::Fire;
	case 2:  return ETD_Element::Water;
	default: return ETD_Element::Stone;
	}
}

FString TD::GetWeaponDisplayName(ETD_Element Element)
{
	switch (Element)
	{
	case ETD_Element::Fire:  return TEXT("EQUIPPED: FIRE BLASTER (Red)");
	case ETD_Element::Water: return TEXT("EQUIPPED: WATER BLASTER (Blue)");
	case ETD_Element::Stone: return TEXT("EQUIPPED: STONE BLASTER (Gray)");
	default:                 return FString();
	}
}

void TD::LoadDefaultElementMaterials(TMap<ETD_Element, TObjectPtr<UMaterialInterface>>& Map)
{
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FireMat(TEXT("/Game/TowerDefense/Materials/M_TD_Fire.M_TD_Fire"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> WaterMat(TEXT("/Game/TowerDefense/Materials/M_TD_Water.M_TD_Water"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> StoneMat(TEXT("/Game/TowerDefense/Materials/M_TD_Stone.M_TD_Stone"));

	Map.Add(ETD_Element::Fire, FireMat.Object);
	Map.Add(ETD_Element::Water, WaterMat.Object);
	Map.Add(ETD_Element::Stone, StoneMat.Object);
}
