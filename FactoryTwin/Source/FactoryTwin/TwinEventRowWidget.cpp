// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinEventRowWidget.h"
#include "Components/TextBlock.h"
#include "TwinViewLibrary.h"
#include "TwinPalette.h"

#define LOCTEXT_NAMESPACE "TwinEventRow"

void UTwinEventRowWidget::SetEvent(const FTwinEvent& InEvent)
{
	EntityId = InEvent.EntityId;

	if (TxtTime)
	{
		TxtTime->SetText(UTwinViewLibrary::FormatClock(InEvent.At));
	}
	if (TxtTarget)
	{
		const FText Target =
			EntityId == TEXT("SERVER") ? LOCTEXT("Server", "서버") :
			EntityId == TEXT("RELAY") ? LOCTEXT("Relay", "중계") :
			FText::FromName(EntityId);
		TxtTarget->SetText(Target);
	}
	if (TxtText)
	{
		TxtText->SetText(InEvent.Text);
		// 글자는 기본 검정, 지연·끊김·이상만 주황 (UI 시안 ⑫)
		TxtText->SetColorAndOpacity(FSlateColor(InEvent.bWarning ? TwinPalette::WarnText() : TwinPalette::Text()));
	}
}

FReply UTwinEventRowWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	UTwinViewLibrary::SelectEntity(this, EntityId); // 줄을 누르면 그 대상을 고름
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
