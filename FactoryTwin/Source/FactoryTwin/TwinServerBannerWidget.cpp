// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinServerBannerWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "FactoryApiSubsystem.h"
#include "TwinViewLibrary.h"

#define LOCTEXT_NAMESPACE "TwinBanner"

void UTwinServerBannerWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UFactoryApiSubsystem* Api = UFactoryApiSubsystem::Get(this);
	if (!Api || !Api->IsEnabled())
	{
		SetVisibility(ESlateVisibility::Collapsed); // Mock 모드: 띠를 쓰지 않음
		return;
	}

	Api->OnServerLostChanged.AddUniqueDynamic(this, &UTwinServerBannerWidget::HandleServerLostChanged);

	if (UWorld* World = GetWorld())
	{
		// 띠가 떠 있는 동안 "n초 전"을 늘리려고 1초마다
		World->GetTimerManager().SetTimer(TickHandle, this, &UTwinServerBannerWidget::HandleTick1s, 1.0f, true);
	}

	Refresh();
}

void UTwinServerBannerWidget::NativeDestruct()
{
	if (UFactoryApiSubsystem* Api = UFactoryApiSubsystem::Get(this))
	{
		Api->OnServerLostChanged.RemoveDynamic(this, &UTwinServerBannerWidget::HandleServerLostChanged);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	Super::NativeDestruct();
}

void UTwinServerBannerWidget::Refresh()
{
	const UFactoryApiSubsystem* Api = UFactoryApiSubsystem::Get(this);
	const bool bShow = Api && Api->IsEnabled() && Api->IsServerLost();

	// 띠는 클릭을 받지 않음 (아래 스트립을 눌러도 선택되게)
	const ESlateVisibility Wanted = bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (GetVisibility() != Wanted)
	{
		SetVisibility(Wanted);
	}

	if (!bShow || !TxtBanner)
	{
		return;
	}

	if (Api->HasEverReceived())
	{
		TxtBanner->SetText(FText::Format(
			LOCTEXT("Lost", "서버 끊김 · 마지막 갱신 {0} · 화면은 그때 값입니다"),
			UTwinViewLibrary::FormatAge(Api->GetLastSuccessSeconds())));
	}
	else
	{
		TxtBanner->SetText(FText::Format(
			LOCTEXT("Never", "서버에 연결하지 못함 · {0}/state"),
			FText::FromString(Api->BaseUrl)));
	}
}

void UTwinServerBannerWidget::HandleServerLostChanged(bool bLost)
{
	Refresh();
}

void UTwinServerBannerWidget::HandleTick1s()
{
	// 숨겨져 있으면 할 일 없음 (끊김은 방송으로 알게 됨)
	if (GetVisibility() != ESlateVisibility::Collapsed)
	{
		Refresh();
	}
}

#undef LOCTEXT_NAMESPACE
