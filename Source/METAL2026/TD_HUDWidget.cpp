#include "TD_HUDWidget.h"

#include "Components/TextBlock.h"

void UTD_HUDWidget::UpdateWaveDisplay(const FString& StatusText, const FString& SubtitleText)
{
	if (WaveInfo)
	{
		WaveInfo->SetText(FText::FromString(StatusText));
	}
	if (UpcomingInfo)
	{
		UpcomingInfo->SetText(FText::FromString(SubtitleText));
	}
}

void UTD_HUDWidget::UpdateCoreHealth(float CurrentHP, float MaxHP)
{
	if (CoreHPText)
	{
		CoreHPText->SetText(FText::FromString(FString::Printf(
			TEXT("FACTORY CORE: %d / %d HP"), FMath::RoundToInt(CurrentHP), FMath::RoundToInt(MaxHP))));
	}
}

void UTD_HUDWidget::UpdateCoins(int32 Coins)
{
	if (CoinsText)
	{
		CoinsText->SetText(FText::FromString(FString::Printf(TEXT("COINS: %d"), Coins)));
	}
}

void UTD_HUDWidget::UpdateWeapon(const FString& WeaponName)
{
	if (WeaponInfo)
	{
		WeaponInfo->SetText(FText::FromString(WeaponName));
	}
}

void UTD_HUDWidget::ShowAlert(const FString& Message)
{
	if (AlertBanner)
	{
		AlertBanner->SetText(FText::FromString(Message));
	}
}
