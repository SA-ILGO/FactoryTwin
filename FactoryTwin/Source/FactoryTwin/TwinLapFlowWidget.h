// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "TwinLapFlowWidget.generated.h"

class UHorizontalBox;
class UDataTable;
class UTwinLapCellWidget;
class UTextBlock;
class UProgressBar;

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

	// 실습 08: 바퀴 요약을 볼 AGV (AGV 1대)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	FName AgvId = TEXT("AGV-001");

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> Cells;

	// ---- 실습 08: 왼쪽 바퀴 요약 (없어도 됨) ----
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtLapBody;    // "BODY-003" / "실은 차체 없음"

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtLapStep;    // "3 / 6 지점"

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> LapProgress; // 파란 막대 (3/6 = 0.5)

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTwinLapCellWidget>> CellWidgets;

	FTimerHandle TickHandle;

	void RefreshLapSummary();

	UFUNCTION()
	void HandleTick1s();

	UFUNCTION()
	void HandleAgvIdChanged(FName ChangedId);

	UFUNCTION()
	void HandleBodyIdChanged(FName ChangedId);
};
