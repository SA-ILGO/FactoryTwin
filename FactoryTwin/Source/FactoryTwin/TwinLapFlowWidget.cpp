// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinLapFlowWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Engine/DataTable.h"
#include "TwinLapCellWidget.h"
#include "TwinViewLibrary.h"

void UTwinLapFlowWidget::NativeConstruct()
{
	Super::NativeConstruct();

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
	}
}
