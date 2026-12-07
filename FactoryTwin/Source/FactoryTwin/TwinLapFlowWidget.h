// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "TwinLapFlowWidget.generated.h"

class UHorizontalBox;
class UDataTable;
class UTwinLapCellWidget;

// 상단 공정 흐름 스트립 (출발 › P1 › P2 › P3 › P4 › 검사).
// 칸은 처음 한 번만 만들고, 그 뒤로는 각 칸이 스스로 고친다.
UCLASS(Abstract)
class FACTORYTWIN_API UTwinLapFlowWidget : public UTwinPanelWidget
{
	GENERATED_BODY()

public:
	// Class Defaults에서 DA_StationDefs 지정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	TObjectPtr<UDataTable> StationDefs;

	// Class Defaults에서 WBP_LapCell 지정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	TSubclassOf<UTwinLapCellWidget> CellClass;

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Cells;
};
