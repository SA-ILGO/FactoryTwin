// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "FactoryTypes.h"
#include "TwinDetailRowWidget.generated.h"

class UTextBlock;

// 같은 줄 위젯을 계속 다시 쓰면서, 값이 바뀐 글자만 고친다.
UCLASS(Abstract)
class FACTORYTWIN_API UTwinDetailRowWidget : public UTwinPanelWidget
{
	GENERATED_BODY()

public:
	// bForce = true 이면 비교 없이 모두 씀 
	UFUNCTION(BlueprintCallable, Category = "Twin")
	void SetRow(const FTwinDetailRow& Row, bool bForce);

protected:
	// 디자이너의 위젯 이름이 같아야 함 
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtLabel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtValue;

private:
	bool bHasRow = false;
	FTwinDetailRow Current;
};
