// Fill out your copyright notice in the Description page of Project Settings.


#include "TwinPanelWidget.h"
#include "Components/Border.h"
#include "TwinPalette.h"
#include "Engine/GameInstance.h"
#include "FactoryStateSubsystem.h"
#include "SelectionSubsystem.h"

UFactoryStateSubsystem* UTwinPanelWidget::GetFactoryStore() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UFactoryStateSubsystem>() : nullptr;

}

USelectionSubsystem* UTwinPanelWidget::GetSelection() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<USelectionSubsystem>() : nullptr;
}

FReply UTwinPanelWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
}


// GT-25: Blueprint row logic still supplies the background; choose readable foregrounds here.
FSlateColor UTwinPanelWidget::GetStateBadgeTextColor() const
{
	const UBorder* Badge = Cast<UBorder>(GetWidgetFromName(TEXT("StateBadge")));
	if (!Badge) return FSlateColor(TwinPalette::TextSub());
	const FLinearColor Bg = Badge->GetBrushColor();
	if (Bg.Equals(TwinPalette::Accent()) || Bg.Equals(TwinPalette::ErrorBar()) || Bg.GetLuminance() < .15f)
		return FSlateColor(FLinearColor::White);
	if (Bg.Equals(TwinPalette::WarnBg())) return FSlateColor(TwinPalette::WarnText());
	if (Bg.Equals(TwinPalette::Selected())) return FSlateColor(TwinPalette::AccentDeep());
	if (Bg.Equals(TwinPalette::ChipGreyBg()) || Bg.Equals(TwinPalette::StepIdleBg())) return FSlateColor(TwinPalette::TextSub());
	return FSlateColor(TwinPalette::Text());
}

ESlateVisibility UTwinPanelWidget::GetLeftCardVisibility() const
{
	const UWidget* Dock = GetWidgetFromName(TEXT("LeftDock"));
	return Dock && !Dock->IsVisible() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible;
}

ESlateVisibility UTwinPanelWidget::GetRightCardVisibility() const
{
	const UWidget* Dock = GetWidgetFromName(TEXT("RightDock"));
	return Dock && !Dock->IsVisible() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible;
}
