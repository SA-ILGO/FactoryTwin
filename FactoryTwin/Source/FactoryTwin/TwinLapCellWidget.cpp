// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinLapCellWidget.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/DataTable.h"
#include "FactoryStateSubsystem.h"
#include "TwinViewLibrary.h"
#include "TwinPerfSubsystem.h"
#include "TwinPalette.h"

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

	RefreshTime(); // 실습 08: 상태가 바뀌면 셋째 줄도 바로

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
	RefreshTime(); // 실습 08: "다음 정지 지점"도 AGV 값으로 정해짐
}

void UTwinLapCellWidget::HandleSelectionChanged(const FSelectionTarget& Target)
{
	RefreshSelected();
}

// ---------------- 실습 08: 셋째 줄 ----------------

namespace
{
	// "02:14"
	FText FormatElapsed(double SinceSeconds)
	{
		const int32 Total = FMath::Max(0, FMath::FloorToInt(FPlatformTime::Seconds() - SinceSeconds));
		return FText::FromString(FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60));
	}
}

void UTwinLapCellWidget::RefreshTime()
{
	if (!TxtSub)
	{
		return;
	}
	const UFactoryStateSubsystem* Store = GetFactoryStore();
	FStationState State;
	if (!Store || !Store->GetStationState(StationId, State))
	{
		TxtSub->SetText(FText::FromString(TEXT("–")));
		TxtSub->SetColorAndOpacity(FSlateColor(TwinPalette::TextMuted()));
		return;
	}

	FText Text = FText::FromString(TEXT("–"));
	FLinearColor Color = TwinPalette::TextSub();

	if (State.Connection != EDataFreshness::Online)
	{
		// 지연·끊김이 먼저 (작업 상태는 믿을 수 없으므로)
		Text = FText::Format(NSLOCTEXT("TwinLapCell", "Late", "{0} · {1}"),
			State.Connection == EDataFreshness::Stale
				? NSLOCTEXT("TwinLapCell", "Stale", "데이터 지연")
				: NSLOCTEXT("TwinLapCell", "Offline", "끊김"),
			UTwinViewLibrary::FormatAge(State.LastReceivedSeconds));
		Color = TwinPalette::WarnBar();
	}
	else if (State.Operation == EOperationState::Working || State.Operation == EOperationState::Waiting
		|| State.Operation == EOperationState::Error)
	{
		// "BODY-003 · 02:14" (상태가 된 시각을 모르면 차체만)
		const FText Body = State.BodyId.IsNone() ? FText::FromString(TEXT("–")) : FText::FromName(State.BodyId);
		Text = State.StateSinceSeconds > 0.0
			? FText::Format(NSLOCTEXT("TwinLapCell", "BodyTime", "{0} · {1}"), Body, FormatElapsed(State.StateSinceSeconds))
			: Body;
	}
	else if (State.Operation == EOperationState::Complete && !State.BodyId.IsNone())
	{
		Text = FText::Format(NSLOCTEXT("TwinLapCell", "Done", "{0} 완료"), FText::FromName(State.BodyId));
	}
	else
	{
		// IDLE: 검사 칸은 직전 결과, 다른 칸은 AGV가 오고 있으면 "다음 정지 지점"
		bool bInspectShown = false;
		if (StationId == TEXT("INSP"))
		{
			const TArray<FBodyState> Bodies = Store->GetAllBodies();
			for (int32 Index = Bodies.Num() - 1; Index >= 0; --Index)
			{
				if (Bodies[Index].Result != EInspectionResult::None)
				{
					Text = FText::Format(NSLOCTEXT("TwinLapCell", "LastResult", "직전 {0} {1}"),
						FText::FromName(Bodies[Index].BodyId),
						Bodies[Index].Result == EInspectionResult::Ok ? FText::FromString(TEXT("OK")) : FText::FromString(TEXT("NG")));
					bInspectShown = true;
					break;
				}
			}
		}
		if (!bInspectShown)
		{
			for (const FAgvState& Agv : Store->GetAllAgvs())
			{
				if (Agv.Motion == EAgvMotion::Moving && Agv.NextStationId == StationId)
				{
					Text = NSLOCTEXT("TwinLapCell", "Next", "다음 정지 지점");
					break;
				}
			}
		}
	}

	TxtSub->SetText(Text);
	TxtSub->SetColorAndOpacity(FSlateColor(Color));
}
