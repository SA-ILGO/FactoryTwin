// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "TwinServerBannerWidget.generated.h"

class UBorder;
class UTextBlock;

// 실습 06: 서버가 2초 넘게 답하지 않으면 상태바 아래에 뜨는 노란 띠.
// "서버 끊김 · 마지막 갱신 12초 전 · 화면은 그때 값". 다시 받으면 사라진다.
// Mock 모드(DefaultGame.ini bEnabled=False)에서는 늘 숨김.
UCLASS(Abstract)
class FACTORYTWIN_API UTwinServerBannerWidget : public UTwinPanelWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> BannerBorder;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtBanner;

private:
	FTimerHandle TickHandle;

	void Refresh();

	UFUNCTION()
	void HandleServerLostChanged(bool bLost);

	UFUNCTION()
	void HandleTick1s();
};
