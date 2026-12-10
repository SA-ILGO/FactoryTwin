// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinStatusBarWidget.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "FactoryApiSubsystem.h"
#include "TwinViewLibrary.h"
#include "Components/Border.h"
#include "TwinBridgeSubsystem.h"
#include "TwinAlarmSubsystem.h"
#include "TwinPalette.h"

#define LOCTEXT_NAMESPACE "TwinStatusBar"

namespace
{
	// 상태바 바탕이 어두워도 밝아도 읽히는 색. 바꾸고 싶으면 여기만
	const FLinearColor LinkOk      = TwinPalette::AccentText();
	const FLinearColor LinkLost    = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("F59E0B")));
	const FLinearColor LinkWaiting = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("94A3B8")));
}

void UTwinStatusBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UFactoryApiSubsystem* Api = UFactoryApiSubsystem::Get(this))
	{
		Api->OnServerLostChanged.AddUniqueDynamic(this, &UTwinStatusBarWidget::HandleServerLostChanged);
	}
	if (UTwinAlarmSubsystem* Alarms = UTwinAlarmSubsystem::Get(this))
	{
		Alarms->OnAlarmsChanged.AddUniqueDynamic(this, &UTwinStatusBarWidget::HandleAlarmsChanged);
	}

	if (UWorld* World = GetWorld())
	{
		// "n초 전"과 시계 때문에 1초마다
		World->GetTimerManager().SetTimer(TickHandle, this, &UTwinStatusBarWidget::HandleTick1s, 1.0f, true);
	}

	RefreshAll();
}

void UTwinStatusBarWidget::NativeDestruct()
{
	if (UFactoryApiSubsystem* Api = UFactoryApiSubsystem::Get(this))
	{
		Api->OnServerLostChanged.RemoveDynamic(this, &UTwinStatusBarWidget::HandleServerLostChanged);
	}
	if (UTwinAlarmSubsystem* Alarms = UTwinAlarmSubsystem::Get(this))
	{
		Alarms->OnAlarmsChanged.RemoveDynamic(this, &UTwinStatusBarWidget::HandleAlarmsChanged);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickHandle);
	}
	Super::NativeDestruct();
}

void UTwinStatusBarWidget::RefreshAll()
{
	const UFactoryApiSubsystem* Api = UFactoryApiSubsystem::Get(this);
	const bool bServer = Api && Api->IsEnabled();

	if (TxtMode)
	{
		TxtMode->SetText(bServer ? LOCTEXT("ModeServer", "● SERVER") : LOCTEXT("ModeMock", "● MOCK"));
	}

	if (TxtLastReceive)
	{
		// 서버 모드: 서버 응답을 마지막으로 받은 때. Mock: 저장소가 마지막으로 받은 때 (실습 04와 같음)
		const FText Age = bServer
			? UTwinViewLibrary::FormatAge(Api->GetLastSuccessSeconds())
			: UTwinViewLibrary::GetLastReceiveText(this);
		TxtLastReceive->SetText(FText::Format(LOCTEXT("LastReceive", "마지막 갱신 {0}"), Age));
	}

	if (TxtClock)
	{
		TxtClock->SetText(UTwinViewLibrary::GetClockText());
	}

	RefreshLink();
	RefreshRelay();
	RefreshAlarm();
}

void UTwinStatusBarWidget::RefreshLink()
{
	if (!TxtLink)
	{
		return;
	}

	const UFactoryApiSubsystem* Api = UFactoryApiSubsystem::Get(this);
	if (!Api || !Api->IsEnabled())
	{
		TxtLink->SetText(LOCTEXT("LinkSim", "● SIM"));
		TxtLink->SetColorAndOpacity(FSlateColor(LinkWaiting));
		return;
	}

	if (Api->IsServerLost())
	{
		TxtLink->SetText(LOCTEXT("LinkLost", "● 서버 끊김"));
		TxtLink->SetColorAndOpacity(FSlateColor(TwinPalette::WarnText()));
	}
	else if (!Api->HasEverReceived())
	{
		TxtLink->SetText(LOCTEXT("LinkWaiting", "● 연결 중…"));
		TxtLink->SetColorAndOpacity(FSlateColor(LinkWaiting));
	}
	else
	{
		TxtLink->SetText(LOCTEXT("LinkOk", "● 서버 연결"));
		TxtLink->SetColorAndOpacity(FSlateColor(LinkOk));
	}
}

void UTwinStatusBarWidget::HandleServerLostChanged(bool bLost)
{
	RefreshLink(); // 끊기는 순간 바로 (1초 타이머를 기다리지 않음)
}

void UTwinStatusBarWidget::HandleTick1s()
{
	RefreshAll();
}

// ---------------- 실습 08 ----------------

void UTwinStatusBarWidget::RefreshRelay()
{
	if (!TxtRelay)
	{
		return;
	}
	const UTwinBridgeSubsystem* Bridge = UTwinBridgeSubsystem::Get(this);
	FText Text;
	FLinearColor Color = TwinPalette::LinkIdle();

	if (!Bridge || !Bridge->IsEnabled())
	{
		Text = LOCTEXT("RelayOff", "● 중계 꺼짐");
	}
	else if (!Bridge->HasEverReceived())
	{
		Text = LOCTEXT("RelayWaiting", "● 중계 기다리는 중");
	}
	else if (Bridge->IsRelayLost())
	{
		Text = LOCTEXT("RelayLost", "● 중계 끊김");
		Color = TwinPalette::WarnText();
	}
	else if (!Bridge->IsRelayCameraOk())
	{
		Text = LOCTEXT("CamOff", "● 웹캠 꺼짐");
		Color = TwinPalette::WarnText();
	}
	else
	{
		Text = LOCTEXT("RelayOk", "● 중계 받는 중");
		Color = TwinPalette::LinkOk();
	}
	TxtRelay->SetText(Text);
	TxtRelay->SetColorAndOpacity(FSlateColor(Color));
}

void UTwinStatusBarWidget::RefreshAlarm()
{
	if (!TxtAlarm)
	{
		return;
	}
	int32 Active = 0;
	int32 Unseen = 0;
	if (const UTwinAlarmSubsystem* Alarms = UTwinAlarmSubsystem::Get(this))
	{
		Alarms->GetAlarmCounts(Active, Unseen);
	}

	TxtAlarm->SetText(Active > 0
		? FText::Format(LOCTEXT("AlarmCount", "▲ 알림 {0}"), Active)
		: LOCTEXT("AlarmNone", "알림 없음"));

	if (TxtAlarm) TxtAlarm->SetColorAndOpacity(FSlateColor(Active > 0 ? FLinearColor::White : TwinPalette::TextSub()));

	if (AlarmBadge)
	{
		// 현장 이상 '발생'(아무도 안 봄)이 있으면 빨강, 그 밖의 활성 알림은 주황, 없으면 투명
		const FLinearColor Badge = Unseen > 0 ? TwinPalette::ErrorBar()
			: Active > 0 ? TwinPalette::WarnBar()
			: TwinPalette::ChipGreyBg();
		AlarmBadge->SetBrushColor(Badge);
	}
}

void UTwinStatusBarWidget::HandleAlarmsChanged()
{
	RefreshAlarm(); // 알림이 생기는 순간 바로
}

#undef LOCTEXT_NAMESPACE
