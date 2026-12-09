// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinLapFlowWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Engine/DataTable.h"
#include "TwinLapCellWidget.h"
#include "TwinViewLibrary.h"
#include "Components/ProgressBar.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "FactoryStateSubsystem.h"

void UTwinLapFlowWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 실습 08: 바퀴 요약과 칸 셋째 줄의 경과 시간
	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnAgvIdChanged.AddUniqueDynamic(this, &UTwinLapFlowWidget::HandleAgvIdChanged);
		Store->OnBodyIdChanged.AddUniqueDynamic(this, &UTwinLapFlowWidget::HandleBodyIdChanged);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(TickHandle, this, &UTwinLapFlowWidget::HandleTick1s, 1.0f, true);
	}
	RefreshLapSummary();

	if (!CellClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: CellClass가 비어 있습니다. Class Defaults에서 WBP_LapCell을 지정하세요."), *GetName());
		return;
	}
	if (!Cells || Cells->GetChildrenCount() > 0)
	{
		return; // 이미 만들었으면 다시 만들지 않음
	}

	const TArray<FName> Ids = UTwinViewLibrary::GetStationIdsInOrder(StationDefs);
	for (int32 Index = 0; Index < Ids.Num(); ++Index)
	{
		if (Index > 0)
		{
			// 칸 사이 화살표 "›"
			UTextBlock* Arrow = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Arrow->SetText(FText::FromString(TEXT("›")));
			Arrow->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("94A3B8")))));
			FSlateFontInfo Font = Arrow->GetFont();
			Font.Size = 16;
			Arrow->SetFont(Font);
			if (UHorizontalBoxSlot* ArrowSlot = Cells->AddChildToHorizontalBox(Arrow))
			{
				ArrowSlot->SetVerticalAlignment(VAlign_Center);
				ArrowSlot->SetPadding(FMargin(4.0f, 0.0f));
			}
		}

		UTwinLapCellWidget* Cell = CreateWidget<UTwinLapCellWidget>(this, CellClass);
		if (!Cell)
		{
			continue;
		}
		if (UHorizontalBoxSlot* CellSlot = Cells->AddChildToHorizontalBox(Cell))
		{
			CellSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		Cell->InitCell(Ids[Index], StationDefs);
		CellWidgets.Add(Cell);
	}
}

void UTwinLapFlowWidget::NativeDestruct()
{
	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnAgvIdChanged.RemoveDynamic(this, &UTwinLapFlowWidget::HandleAgvIdChanged);
		Store->OnBodyIdChanged.RemoveDynamic(this, &UTwinLapFlowWidget::HandleBodyIdChanged);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	Super::NativeDestruct();
}

void UTwinLapFlowWidget::HandleTick1s()
{
	// 시간이 흐르는 줄(경과 시간·"n초 전")만. 칸을 다시 만들지 않는다
	for (UTwinLapCellWidget* Cell : CellWidgets)
	{
		if (Cell)
		{
			Cell->RefreshTime();
		}
	}
}

void UTwinLapFlowWidget::HandleAgvIdChanged(FName ChangedId)
{
	if (ChangedId == AgvId)
	{
		RefreshLapSummary();
	}
}

void UTwinLapFlowWidget::HandleBodyIdChanged(FName ChangedId)
{
	RefreshLapSummary(); // 실린 차체의 진행이 바뀌었을 수 있음
}

void UTwinLapFlowWidget::RefreshLapSummary()
{
	const UFactoryStateSubsystem* Store = GetFactoryStore();
	FAgvState Agv;
	FBodyState Body;
	const bool bHasBody = Store && Store->GetAgvState(AgvId, Agv) && !Agv.CarrierBodyId.IsNone();
	const bool bKnownBody = bHasBody && Store->GetBodyState(Agv.CarrierBodyId, Body);

	if (TxtLapBody)
	{
		TxtLapBody->SetText(bHasBody ? FText::FromName(Agv.CarrierBodyId)
			: NSLOCTEXT("TwinLapFlow", "NoBody", "실은 차체 없음"));
	}

	int32 Step = 0;
	int32 Total = 0;
	if (bKnownBody)
	{
		UTwinViewLibrary::GetBodyProgress(StationDefs, Body, Step, Total);
	}
	if (TxtLapStep)
	{
		TxtLapStep->SetText(bKnownBody
			? FText::Format(NSLOCTEXT("TwinLapFlow", "Step", "{0} / {1} 지점"), Step, Total)
			: FText::FromString(TEXT("–")));
	}
	if (LapProgress)
	{
		LapProgress->SetPercent(Total > 0 ? static_cast<float>(Step) / Total : 0.0f);
	}
}
