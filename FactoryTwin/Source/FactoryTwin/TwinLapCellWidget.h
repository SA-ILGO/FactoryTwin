// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "SelectionSubsystem.h"
#include "TwinLapCellWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class UDataTable;

// 자기 정지 지점의 방송만 듣고 자기만 고친다.
UCLASS(Abstract)
class FACTORYTWIN_API UTwinLapCellWidget : public UTwinPanelWidget
{
	GENERATED_BODY()

public:
	// 스트립이 칸을 만든 직후 부른다
	UFUNCTION(BlueprintCallable, Category = "Twin")
	void InitCell(FName InStationId, UDataTable* InStationDefs);

	UFUNCTION(BlueprintPure, Category = "Twin")
	FName GetStationId() const { return StationId; }

protected:
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> CellBorder;   // 칸 바탕. 선택되면 연한 남색

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ZoneBar;       // 위쪽 구역색 띠

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtTitle;  // "2 P2 차체"

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> StateBadge;   // 상태색 배지

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtState;  // "WORK"

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtAgv;    // "▲ AGV-001" / "→ AGV-001"

private:
	FName StationId;

	UPROPERTY()
	TObjectPtr<UDataTable> StationDefs;

	void RefreshStation();
	void RefreshAgv();
	void RefreshSelected();

	UFUNCTION()
	void HandleStationIdChanged(FName ChangedId);

	UFUNCTION()
	void HandleAgvIdChanged(FName ChangedId);

	UFUNCTION()
	void HandleSelectionChanged(const FSelectionTarget& Target);
};
