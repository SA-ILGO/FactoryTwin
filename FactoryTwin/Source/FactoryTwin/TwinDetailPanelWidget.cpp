// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinDetailPanelWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "TwinPalette.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "FactoryStateSubsystem.h"
#include "TwinViewLibrary.h"
#include "TwinDetailRowWidget.h"
#include "TwinPerfSubsystem.h"

#define LOCTEXT_NAMESPACE "TwinDetail"

void UTwinDetailPanelWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (USelectionSubsystem* Selection = GetSelection())
	{
		Selection->OnSelectionChanged.AddUniqueDynamic(this, &UTwinDetailPanelWidget::HandleSelectionChanged);
	}
	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		// 저장소에 더한 "ID만 알리는 방송"을 듣는다
		Store->OnStationIdChanged.AddUniqueDynamic(this, &UTwinDetailPanelWidget::HandleStationIdChanged);
		Store->OnAgvIdChanged.AddUniqueDynamic(this, &UTwinDetailPanelWidget::HandleAgvIdChanged);
	}
	if (UWorld* World = GetWorld())
	{
		// "0.4초 전", "12초째", 웹캠 위치 같은 시간에 따라 바뀌는 줄 때문에 1초마다 값만 다시 확인
		World->GetTimerManager().SetTimer(TickHandle, this, &UTwinDetailPanelWidget::HandleTick1s, 1.0f, true);
	}
	Refresh();
}

void UTwinDetailPanelWidget::NativeDestruct()
{
	if (USelectionSubsystem* Selection = GetSelection())
	{
		Selection->OnSelectionChanged.RemoveDynamic(this, &UTwinDetailPanelWidget::HandleSelectionChanged);
	}
	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnStationIdChanged.RemoveDynamic(this, &UTwinDetailPanelWidget::HandleStationIdChanged);
		Store->OnAgvIdChanged.RemoveDynamic(this, &UTwinDetailPanelWidget::HandleAgvIdChanged);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	Super::NativeDestruct();
}

FSelectionTarget UTwinDetailPanelWidget::CurrentTarget() const
{
	const USelectionSubsystem* Selection = GetSelection();
	return Selection ? Selection->GetSelection() : FSelectionTarget();
}

// ---------------- 그리기 ----------------

void UTwinDetailPanelWidget::Refresh()
{
	const double StartSeconds = FPlatformTime::Seconds();
	UTwinPerfSubsystem::TwinCount(this, ETwinPerfCounter::DetailRefresh);

	FText Title;
	FText Subtitle;
	TArray<FTwinDetailRow> Rows;
	const bool bHasTarget = UTwinViewLibrary::BuildDetail(this, StationDefs, CurrentTarget(), Title, Subtitle, Rows);

	if (TxtTitle && TxtSubtitle && TxtEmpty)
	{
		if (bHasTarget)
		{
			TxtTitle->SetText(Title);
			TxtSubtitle->SetText(Subtitle);
			TxtEmpty->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			TxtTitle->SetText(LOCTEXT("NoSelection", "선택 없음"));
			TxtSubtitle->SetText(FText::GetEmpty());
			TxtEmpty->SetVisibility(ESlateVisibility::Visible);
		}
	}

	if (BatteryBlocks)
	{
		const FSelectionTarget Target = CurrentTarget();
		FAgvState Agv;
		const UFactoryStateSubsystem* Store = GetFactoryStore();
		const bool bAgv = Target.Kind == ESelectionKind::Agv && Store && Store->GetAgvState(Target.Id, Agv);
		BatteryBlocks->SetVisibility(bAgv ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (bAgv)
		{
			for (int32 Index = 0; Index < 5; ++Index)
				if (USizeBox* Size = Cast<USizeBox>(BatteryBlocks->GetChildAt(Index)))
					if (UBorder* Block = Cast<UBorder>(Size->GetContent()))
						Block->SetBrushColor(Index < Agv.BatteryLevel ? TwinPalette::Accent() : TwinPalette::Line());
			if (TxtBattery) TxtBattery->SetText(Agv.BatteryLevel > 0
				? FText::Format(LOCTEXT("BatteryBars", "배터리 {0}칸"), Agv.BatteryLevel)
				: LOCTEXT("BatteryUnknown", "배터리 확인 안 됨"));
		}
	}
	ShowRows(Rows);

	UTwinPerfSubsystem::AddUiTime(this, FPlatformTime::Seconds() - StartSeconds);
}

void UTwinDetailPanelWidget::ShowRows(const TArray<FTwinDetailRow>& Rows)
{
	if (!DetailRows)
	{
		return;
	}

	if (!UTwinPerfSubsystem::IsUiOptimized())
	{
		// 매번 모두 지우고 새로 만든다 (비교용으로 남겨 둠)
		DetailRows->ClearChildren();
		for (const FTwinDetailRow& Row : Rows)
		{
			if (UTwinDetailRowWidget* RowWidget = CreateRow())
			{
				RowWidget->SetRow(Row, true);
			}
		}
		return;
	}

	// 있는 줄을 다시 쓰고, 모자랄 때만 새로 만든다
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		UTwinDetailRowWidget* RowWidget = Cast<UTwinDetailRowWidget>(DetailRows->GetChildAt(Index));
		if (!RowWidget)
		{
			RowWidget = CreateRow();
			if (!RowWidget)
			{
				return;
			}
		}
		if (RowWidget->GetVisibility() != ESlateVisibility::Visible)
		{
			RowWidget->SetVisibility(ESlateVisibility::Visible);
		}
		RowWidget->SetRow(Rows[Index], false); // 바뀐 글자만 고침
	}

	// 남는 줄은 지우지 않고 숨김 (공정 8줄 ↔ AGV 10줄을 오갈 때 다시 씀)
	for (int32 Index = Rows.Num(); Index < DetailRows->GetChildrenCount(); ++Index)
	{
		UWidget* Extra = DetailRows->GetChildAt(Index);
		if (Extra && Extra->GetVisibility() != ESlateVisibility::Collapsed)
		{
			Extra->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

UTwinDetailRowWidget* UTwinDetailPanelWidget::CreateRow()
{
	if (!RowClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: RowClass가 비어 있습니다. Class Defaults에서 WBP_DetailRow를 지정하세요."), *GetName());
		return nullptr;
	}

	UTwinDetailRowWidget* RowWidget = CreateWidget<UTwinDetailRowWidget>(this, RowClass);
	if (RowWidget)
	{
		DetailRows->AddChildToVerticalBox(RowWidget);
		UTwinPerfSubsystem::TwinCount(this, ETwinPerfCounter::DetailRowCreated);
	}
	return RowWidget;
}

// ---------------- 이벤트 ----------------

void UTwinDetailPanelWidget::HandleSelectionChanged(const FSelectionTarget& Target)
{
	Refresh();
}

void UTwinDetailPanelWidget::HandleStationIdChanged(FName StationId)
{
	if (UTwinPerfSubsystem::IsUiOptimized())
	{
		// 지금 보고 있는 공정의 방송이 아니면 무시
		const FSelectionTarget Target = CurrentTarget();
		if (!(Target.Kind == ESelectionKind::Station && Target.Id == StationId))
		{
			return;
		}
	}
	Refresh();
}

void UTwinDetailPanelWidget::HandleAgvIdChanged(FName AgvId)
{
	if (UTwinPerfSubsystem::IsUiOptimized())
	{
		// 그 AGV를 보고 있거나, 공정을 보고 있을 때만 (공정 상세에도 'AGV' 줄이 있음)
		const FSelectionTarget Target = CurrentTarget();
		const bool bThisAgv = Target.Kind == ESelectionKind::Agv && Target.Id == AgvId;
		const bool bAnyStation = Target.Kind == ESelectionKind::Station;
		if (!bThisAgv && !bAnyStation)
		{
			return;
		}
	}
	Refresh();
}

void UTwinDetailPanelWidget::HandleTick1s()
{
	// 줄을 다시 만들지 않고, 바뀐 글자(경과 시간)만 고친다
	Refresh();
}

#undef LOCTEXT_NAMESPACE
