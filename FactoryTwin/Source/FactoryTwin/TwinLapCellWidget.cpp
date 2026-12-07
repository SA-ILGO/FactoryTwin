// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinLapCellWidget.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/DataTable.h"
#include "FactoryStateSubsystem.h"
#include "TwinViewLibrary.h"
#include "TwinPerfSubsystem.h"

namespace
{
	const FLinearColor CellNormal = FLinearColor::White;
	const FLinearColor CellSelected = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("E0E7F5")));
	const FLinearColor AgvHereColor = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("20305F")));
	const FLinearColor AgvComingColor = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("64748B")));
}

void UTwinLapCellWidget::InitCell(FName InStationId, UDataTable* InStationDefs)
{
	StationId = InStationId;
	StationDefs = InStationDefs;

	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnStationIdChanged.AddUniqueDynamic(this, &UTwinLapCellWidget::HandleStationIdChanged);
		Store->OnAgvIdChanged.AddUniqueDynamic(this, &UTwinLapCellWidget::HandleAgvIdChanged);
	}
	if (USelectionSubsystem* Selection = GetSelection())
	{
		Selection->OnSelectionChanged.AddUniqueDynamic(this, &UTwinLapCellWidget::HandleSelectionChanged);
	}

	RefreshStation();
	RefreshAgv();
	RefreshSelected();
}

void UTwinLapCellWidget::NativeDestruct()
{
	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnStationIdChanged.RemoveDynamic(this, &UTwinLapCellWidget::HandleStationIdChanged);
		Store->OnAgvIdChanged.RemoveDynamic(this, &UTwinLapCellWidget::HandleAgvIdChanged);
	}
	if (USelectionSubsystem* Selection = GetSelection())
	{
		Selection->OnSelectionChanged.RemoveDynamic(this, &UTwinLapCellWidget::HandleSelectionChanged);
	}
	Super::NativeDestruct();
}

FReply UTwinLapCellWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 칸을 누르면 그 정지 지점을 고름 
	if (USelectionSubsystem* Selection = GetSelection())
	{
		Selection->SelectStation(StationId);
	}
	return FReply::Handled();
}

// ---------------- 그리기 ----------------

void UTwinLapCellWidget::RefreshStation()
{
	if (!TxtTitle || !TxtState || !StateBadge || !ZoneBar)
	{
		return;
	}
	const double StartSeconds = FPlatformTime::Seconds();
	UTwinPerfSubsystem::TwinCount(this, ETwinPerfCounter::StripRefresh);

	FText Title;
	FText StateText;
	FLinearColor StateColor;
	FLinearColor ZoneColor;
	// 상태 글자(IDLE/WAIT/WORK/DONE/FAULT)와 색은 목록 줄과 같은 함수 한 곳에서 나온다
	UTwinViewLibrary::GetStationRowView(this, StationDefs, StationId, Title, StateText, StateColor, ZoneColor);

	TxtTitle->SetText(Title);
	TxtState->SetText(StateText);
	StateBadge->SetBrushColor(StateColor);
	ZoneBar->SetColorAndOpacity(ZoneColor);

	UTwinPerfSubsystem::AddUiTime(this, FPlatformTime::Seconds() - StartSeconds);
}

void UTwinLapCellWidget::RefreshAgv()
{
	if (!TxtAgv)
	{
		return;
	}
	FText Text;
	bool bVisible = false;
	bool bHere = false;
	UTwinViewLibrary::GetAgvMarkerForStation(this, StationId, Text, bVisible, bHere);

	TxtAgv->SetText(Text);
	TxtAgv->SetColorAndOpacity(FSlateColor(bHere ? AgvHereColor : AgvComingColor));
	// Hidden: 자리는 차지해서 칸 높이가 흔들리지 않음
	TxtAgv->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

void UTwinLapCellWidget::RefreshSelected()
{
	if (!CellBorder)
	{
		return;
	}
	const USelectionSubsystem* Selection = GetSelection();
	const bool bSelected = Selection && Selection->IsSelected(ESelectionKind::Station, StationId);
	CellBorder->SetBrushColor(bSelected ? CellSelected : CellNormal);
}

// ---------------- 이벤트 ----------------

void UTwinLapCellWidget::HandleStationIdChanged(FName ChangedId)
{
	if (UTwinPerfSubsystem::IsUiOptimized() && ChangedId != StationId)
	{
		return;
	}
	RefreshStation();
}

void UTwinLapCellWidget::HandleAgvIdChanged(FName ChangedId)
{
	// AGV 표시는 어느 칸에 있을지 모르므로 AGV 방송마다 확인 (AGV 1대라 가벼움)
	RefreshAgv();
}

void UTwinLapCellWidget::HandleSelectionChanged(const FSelectionTarget& Target)
{
	RefreshSelected();
}
