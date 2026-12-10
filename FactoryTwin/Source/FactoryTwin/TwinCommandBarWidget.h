// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "SelectionSubsystem.h"
#include "TwinCommandBarWidget.generated.h"

class UButton;
class UTextBlock;

// 실습 08: 오른쪽 상세 아래의 요청 버튼 자리 (WBP_CommandBar의 부모). UI 시안 ⑨ '허용 명령'.
// v0.2 5절: 트윈은 두 번째 현장 화면이라 요청만 보낸다 (hmi/2/report). 이번에는 두 가지만:
//  - 정지 요청 STOP: AGV를 골랐을 때
//  - 봤다 SEEN: '발생' 단계 이상이 있는 정지 지점을 골랐을 때
// 오늘은 "지금 누를 수 있는지"와 못 누르는 이유만 보여 준다. 실제로 보내기는 실습 10 (UDP 47801)
UCLASS(Abstract)
class FACTORYTWIN_API UTwinCommandBarWidget : public UTwinPanelWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Twin")
	void Refresh();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BtnStop;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtStopReason;  // "" / "AGV를 고르면 누를 수 있음" / "중계 끊김" …

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BtnSeen;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtSeenReason;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtStop;
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtSeen;

private:
	FTimerHandle TickHandle;

	// 비었으면 누를 수 있음
	FText StopBlockedReason(const FSelectionTarget& Target) const;
	FText SeenBlockedReason(const FSelectionTarget& Target) const;

	UFUNCTION()
	void HandleSelectionChanged(const FSelectionTarget& Target);

	UFUNCTION()
	void HandleTick();

	UFUNCTION()
	void HandleStopClicked();

	UFUNCTION()
	void HandleSeenClicked();
};
