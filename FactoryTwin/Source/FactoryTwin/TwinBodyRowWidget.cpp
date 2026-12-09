// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinBodyRowWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "FactoryStateSubsystem.h"
#include "TwinViewLibrary.h"
#include "TwinPalette.h"

void UTwinBodyRowWidget::InitRow(FName InBodyId, UDataTable* InStationDefs)
{
	BodyId = InBodyId;
	StationDefs = InStationDefs;

	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnBodyIdChanged.AddUniqueDynamic(this, &UTwinBodyRowWidget::HandleBodyIdChanged);
		// "P2 · 3/6"의 P2는 정지 지점 값에서 오므로 정지 지점 방송도 듣는다
		Store->OnStationIdChanged.AddUniqueDynamic(this, &UTwinBodyRowWidget::HandleStationIdChanged);
	}
	if (USelectionSubsystem* Selection = GetSelection())
	{
		Selection->OnSelectionChanged.AddUniqueDynamic(this, &UTwinBodyRowWidget::HandleSelectionChanged);
	}

	RefreshBody();
	RefreshSelected();
}

void UTwinBodyRowWidget::NativeDestruct()
{
	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnBodyIdChanged.RemoveDynamic(this, &UTwinBodyRowWidget::HandleBodyIdChanged);
		Store->OnStationIdChanged.RemoveDynamic(this, &UTwinBodyRowWidget::HandleStationIdChanged);
	}
	if (USelectionSubsystem* Selection = GetSelection())
	{
		Selection->OnSelectionChanged.RemoveDynamic(this, &UTwinBodyRowWidget::HandleSelectionChanged);
	}
	Super::NativeDestruct();
}

FReply UTwinBodyRowWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (USelectionSubsystem* Selection = GetSelection())
	{
		Selection->SelectBody(BodyId);
	}
	return FReply::Handled();
}

void UTwinBodyRowWidget::RefreshBody()
{
	if (!TxtBody || !TxtState || !StateBadge)
	{
		return;
	}

	FText Title;
	FText StateText;
	FLinearColor StateColor;
	bool bOutline = false;
	UTwinViewLibrary::GetBodyRowView(this, StationDefs, BodyId, Title, StateText, StateColor, bOutline);

	TxtBody->SetText(Title);
	TxtState->SetText(StateText);

	if (bOutline)
	{
		// NG: 흰 바탕 + 진한 글자. 외곽선은 WBP의 StateBadge 바깥 Border(진한 남색 1px)로 그린다
		StateBadge->SetBrushColor(FLinearColor::White);
		TxtState->SetColorAndOpacity(FSlateColor(TwinPalette::Text()));
	}
	else
	{
		StateBadge->SetBrushColor(StateColor);
		TxtState->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	}
}

void UTwinBodyRowWidget::RefreshSelected()
{
	if (!RowBorder)
	{
		return;
	}
	const USelectionSubsystem* Selection = GetSelection();
	const bool bSelected = Selection && Selection->IsSelected(ESelectionKind::Body, BodyId);
	RowBorder->SetBrushColor(bSelected ? TwinPalette::Selected() : FLinearColor::White);
}

void UTwinBodyRowWidget::HandleBodyIdChanged(FName ChangedId)
{
	if (ChangedId == BodyId)
	{
		RefreshBody();
	}
}

void UTwinBodyRowWidget::HandleStationIdChanged(FName ChangedId)
{
	// 차체가 정지 지점을 옮겨 다니므로 어느 지점이 바뀌어도 한 번 다시 계산 (차체 몇 대라 가벼움)
	RefreshBody();
}

void UTwinBodyRowWidget::HandleSelectionChanged(const FSelectionTarget& Target)
{
	RefreshSelected();
}
