// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinAlarmListWidget.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "TwinAlarmRowWidget.h"
#include "TwinAlarmSubsystem.h"
#include "TwinPalette.h"

#define LOCTEXT_NAMESPACE "TwinAlarmList"

void UTwinAlarmListWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UTwinAlarmSubsystem* Alarms = UTwinAlarmSubsystem::Get(this))
	{
		Alarms->OnAlarmsChanged.AddUniqueDynamic(this, &UTwinAlarmListWidget::HandleAlarmsChanged);
	}
	Refresh();
}

void UTwinAlarmListWidget::NativeDestruct()
{
	if (UTwinAlarmSubsystem* Alarms = UTwinAlarmSubsystem::Get(this))
	{
		Alarms->OnAlarmsChanged.RemoveDynamic(this, &UTwinAlarmListWidget::HandleAlarmsChanged);
	}
	Super::NativeDestruct();
}

void UTwinAlarmListWidget::HandleAlarmsChanged()
{
	Refresh();
}

void UTwinAlarmListWidget::Refresh()
{
	const UTwinAlarmSubsystem* AlarmSystem = UTwinAlarmSubsystem::Get(this);
	const TArray<FTwinAlarm> List = AlarmSystem ? AlarmSystem->GetAlarms() : TArray<FTwinAlarm>();

	int32 Active = 0;
	int32 Unseen = 0;
	if (AlarmSystem)
	{
		AlarmSystem->GetAlarmCounts(Active, Unseen);
	}

	if (TxtHeader)
	{
		TxtHeader->SetText(FText::Format(LOCTEXT("Header", "활성 {0} · 미확인 {1}"), Active, Unseen));
		TxtHeader->SetColorAndOpacity(FSlateColor(Active > 0 ? TwinPalette::Text() : TwinPalette::TextSub()));
	}
	if (TxtEmpty)
	{
		TxtEmpty->SetVisibility(List.Num() == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (!AlarmRows || !RowClass)
	{
		if (!RowClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: RowClass가 비어 있습니다. Class Defaults에서 WBP_AlarmRow를 지정하세요."), *GetName());
		}
		return;
	}

	// 있는 줄을 다시 쓰고, 모자랄 때만 새로 만든다
	for (int32 Index = 0; Index < List.Num(); ++Index)
	{
		UTwinAlarmRowWidget* Row = Cast<UTwinAlarmRowWidget>(AlarmRows->GetChildAt(Index));
		if (!Row)
		{
			Row = CreateWidget<UTwinAlarmRowWidget>(this, RowClass);
			if (!Row)
			{
				break;
			}
			AlarmRows->AddChild(Row);
		}
		Row->SetAlarm(List[Index], StationDefs);
		Row->SetVisibility(ESlateVisibility::Visible);
	}
	// 남는 줄은 접어 둠 (지우지 않고 다음에 다시 씀)
	for (int32 Index = List.Num(); Index < AlarmRows->GetChildrenCount(); ++Index)
	{
		if (UWidget* Extra = AlarmRows->GetChildAt(Index))
		{
			Extra->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

#undef LOCTEXT_NAMESPACE
