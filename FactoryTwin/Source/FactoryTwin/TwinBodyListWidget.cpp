// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinBodyListWidget.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "FactoryStateSubsystem.h"
#include "TwinBodyRowWidget.h"

#define LOCTEXT_NAMESPACE "TwinBodyList"

void UTwinBodyListWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnBodyListChanged.AddUniqueDynamic(this, &UTwinBodyListWidget::HandleBodyListChanged);
	}
	Rebuild();
}

void UTwinBodyListWidget::NativeDestruct()
{
	if (UFactoryStateSubsystem* Store = GetFactoryStore())
	{
		Store->OnBodyListChanged.RemoveDynamic(this, &UTwinBodyListWidget::HandleBodyListChanged);
	}
	Super::NativeDestruct();
}

void UTwinBodyListWidget::HandleBodyListChanged()
{
	Rebuild();
}

void UTwinBodyListWidget::Rebuild()
{
	const UFactoryStateSubsystem* Store = GetFactoryStore();
	const TArray<FBodyState> Bodies = Store ? Store->GetAllBodies() : TArray<FBodyState>();

	if (TxtHeader)
	{
		TxtHeader->SetText(FText::Format(LOCTEXT("Header", "차체 · {0}"), Bodies.Num()));
	}
	if (TxtEmpty)
	{
		TxtEmpty->SetVisibility(Bodies.Num() == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (!BodyRows)
	{
		return;
	}
	if (!RowClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: RowClass가 비어 있습니다. Class Defaults에서 WBP_BodyRow를 지정하세요."), *GetName());
		return;
	}

	// 차체가 들어오거나 빠질 때만 불리므로 (한 바퀴에 한두 번) 줄을 새로 만든다
	BodyRows->ClearChildren();
	const int32 Count = FMath::Min(Bodies.Num(), MaxRows);
	for (int32 Shown = 0; Shown < Count; ++Shown)
	{
		// 서버는 오래된 것 → 최근 순서로 주므로 뒤에서부터 = 최근이 위
		const FBodyState& Body = Bodies[Bodies.Num() - 1 - Shown];
		UTwinBodyRowWidget* Row = CreateWidget<UTwinBodyRowWidget>(this, RowClass);
		if (!Row)
		{
			continue;
		}
		BodyRows->AddChild(Row);
		Row->InitRow(Body.BodyId, StationDefs);
	}
}

#undef LOCTEXT_NAMESPACE
