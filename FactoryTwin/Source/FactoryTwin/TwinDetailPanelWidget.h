// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "SelectionSubsystem.h"
#include "FactoryTypes.h"
#include "TwinDetailPanelWidget.generated.h"

class UTextBlock;
class UHorizontalBox;
class UVerticalBox;
class UDataTable;
class UTwinDetailRowWidget;

UCLASS(Abstract)
class FACTORYTWIN_API UTwinDetailPanelWidget : public UTwinPanelWidget
{
	GENERATED_BODY()

public:
	// 블루프린트 Class Defaults에서 DA_StationDefs 지정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	TObjectPtr<UDataTable> StationDefs;

	// 블루프린트 Class Defaults에서 WBP_DetailRow 지정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	TSubclassOf<UTwinDetailRowWidget> RowClass;

	UFUNCTION(BlueprintCallable, Category = "Twin")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 디자이너 위젯 이름이 같아야 함
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtTitle;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtSubtitle;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtEmpty;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> DetailRows;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> BatteryBlocks;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtBattery;

private:
	FTimerHandle TickHandle;

	void ShowRows(const TArray<FTwinDetailRow>& Rows);
	UTwinDetailRowWidget* CreateRow();
	FSelectionTarget CurrentTarget() const;

	UFUNCTION()
	void HandleSelectionChanged(const FSelectionTarget& Target);

	UFUNCTION()
	void HandleStationIdChanged(FName StationId);

	UFUNCTION()
	void HandleAgvIdChanged(FName AgvId);

	UFUNCTION()
	void HandleTick1s();
};
