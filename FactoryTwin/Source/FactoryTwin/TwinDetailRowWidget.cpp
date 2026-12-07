// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinDetailRowWidget.h"
#include "Components/TextBlock.h"
#include "TwinPerfSubsystem.h"

void UTwinDetailRowWidget::SetRow(const FTwinDetailRow& Row, bool bForce)
{
	if (!TxtLabel || !TxtValue)
	{
		return;
	}

	const bool bAll = bForce || !bHasRow;
	int32 Changed = 0;

	if (bAll || !Current.Label.EqualTo(Row.Label))
	{
		TxtLabel->SetText(Row.Label);
		++Changed;
	}
	if (bAll || !Current.Value.EqualTo(Row.Value))
	{
		TxtValue->SetText(Row.Value);
		++Changed;
	}
	if (bAll || !Current.ValueColor.Equals(Row.ValueColor))
	{
		TxtValue->SetColorAndOpacity(FSlateColor(Row.ValueColor));
		++Changed;
	}

	Current = Row;
	bHasRow = true;

	if (Changed > 0)
	{
		UTwinPerfSubsystem::TwinCount(this, ETwinPerfCounter::DetailTextSet, Changed);
	}
}
