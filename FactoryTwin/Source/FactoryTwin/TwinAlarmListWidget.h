// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "TwinAlarmListWidget.generated.h"

class UPanelWidget;
class UTextBlock;
class UDataTable;
class UTwinAlarmRowWidget;

// 실습 08: 아래 왼쪽 알림 (WBP_AlarmList의 부모). UI 시안 ⑪
// 줄은 모자랄 때만 새로 만들고 남는 줄은 접어 둔다 (상세 패널과 같은 방식)
UCLASS(Abstract)
class FACTORYTWIN_API UTwinAlarmListWidget : public UTwinPanelWidget
{
	GENERATED_BODY()

public:
	// Class Defaults에서 DA_StationDefs 지정 (대상 이름 "P4 의장")
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	TObjectPtr<UDataTable> StationDefs;

	// Class Defaults에서 WBP_AlarmRow 지정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	TSubclassOf<UTwinAlarmRowWidget> RowClass;

	UFUNCTION(BlueprintCallable, Category = "Twin")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtHeader;   // "활성 2 · 미확인 1"

	// ScrollBox 또는 VerticalBox. 줄이 여기에 들어감
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> AlarmRows;

	// 없어도 됨: "알림 없음"
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtEmpty;

private:
	UFUNCTION()
	void HandleAlarmsChanged();
};
