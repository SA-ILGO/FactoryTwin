// Fill out your copyright notice in the Description page of Project Settings.
#include "MockFactoryFeed.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "FactoryMap.h"
#include "FactoryStateSubsystem.h"
#include "FactoryApiSubsystem.h"
#include "TwinBridgeSubsystem.h"

namespace
{
	// 실습 07: 중계가 이 AGV의 값을 넣고 있으면 Mock은 AGV를 보내지 않는다 (공정 시나리오는 계속)
	bool IsAgvFromRelay(const UObject* Context, FName AgvId)
	{
		const UTwinBridgeSubsystem* Bridge = UTwinBridgeSubsystem::Get(Context);
		return Bridge && Bridge->IsAgvLiveFromRelay(AgvId);
	}
}
AMockFactoryFeed::AMockFactoryFeed()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
	StationIds = { TEXT("LOAD"), TEXT("P1"), TEXT("P2"), TEXT("P3"), TEXT("P4"), TEXT("INSP") };
}
UFactoryStateSubsystem* AMockFactoryFeed::GetStore() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UFactoryStateSubsystem>() : nullptr;
}
void AMockFactoryFeed::BeginPlay()
{
	Super::BeginPlay();

	// 실습 06: 서버(/state)에서 받는 중이면 Mock은 쉰다. 두 곳이 같은 저장소에 쓰면 값이 섞임
	if (const UFactoryApiSubsystem* Api = UFactoryApiSubsystem::Get(this))
	{
		if (Api->IsEnabled())
		{
			bAutoScenario = false;
			UE_LOG(LogTemp, Display, TEXT("[Mock] 서버 모드라 쉽니다 (DefaultGame.ini bEnabled=False면 다시 동작)"));
			return;
		}
	}

	Map = Cast<AFactoryMap>(UGameplayStatics::GetActorOfClass(this, AFactoryMap::StaticClass()));
	// 첫 상태: 모든 공정 IDLE, AGV는 LOAD에 서 있음
	for (const FName& Id : StationIds)
	{
		Send(Id, EOperationState::Idle, NAME_None);
	}
	StopIndex = 0;
	Phase = 0;
	BatteryLevel = FMath::Clamp(StartBatteryLevel, 1, 5);
	AgvMode = EAgvMode::Auto;
	SendAgv(EAgvMotion::Stopped, 0, NextIndex(0), EPositionSource::StationConfirmed);
	GetWorldTimerManager().SetTimer(
		HeartbeatTimer, this, &AMockFactoryFeed::SendHeartbeats, HeartbeatSeconds, true);
	if (bAutoScenario)
	{
		Schedule(1.0f);
	}
}
void AMockFactoryFeed::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}
FName AMockFactoryFeed::CurrentBody() const
{
	return FName(*FString::Printf(TEXT("BODY-%03d"), BodyCounter));
}
FName AMockFactoryFeed::CurrentJob() const
{
	return FName(*FString::Printf(TEXT("JOB-%03d"), BodyCounter));
}
ELampState AMockFactoryFeed::LampForOperation(EOperationState Operation)
{
	// 가정: 현장 LED 규칙(설명서)이 정해지면 고친다
	switch (Operation)
	{
	case EOperationState::Waiting:  return ELampState::YellowBlink; // 허가 대기
	case EOperationState::Working:  return ELampState::Green;
	case EOperationState::Complete: return ELampState::Green;
	case EOperationState::Error:    return ELampState::RedBlink;
	default:                        return ELampState::Off;
	}
}
int32 AMockFactoryFeed::NextIndex(int32 Index) const
{
	return StationIds.Num() > 0 ? (Index + 1) % StationIds.Num() : 0;
}
float AMockFactoryFeed::TravelSeconds(int32 FromIndex, int32 ToIndex) const
{
	if (!Map || !StationIds.IsValidIndex(FromIndex) || !StationIds.IsValidIndex(ToIndex))
	{
		return 3.0f;
	}
	const float Distance = Map->ForwardDistance(
		Map->GetStopDistance(StationIds[FromIndex]),
		Map->GetStopDistance(StationIds[ToIndex]));
	return FMath::Max(0.5f, Distance / TravelSpeed);
}
void AMockFactoryFeed::Send(FName StationId, EOperationState Operation, FName BodyId)
{
	if (CutStations.Contains(StationId))
	{
		return; // 통신이 끊김: 메시지가 사라짐
	}
	if (UFactoryStateSubsystem* Store = GetStore())
	{
		FStationState Update;
		Update.StationId = StationId;
		Update.Operation = Operation;
		Update.Lamp = LampForOperation(Operation);
		Update.BodyId = BodyId;
		Update.JobId = BodyId.IsNone() ? NAME_None : CurrentJob(); // 차체가 있을 때만 작업 번호
		Update.Source = EDataSource::Simulated;
		Store->ApplyStationUpdate(Update); // StateSinceSeconds = 0 → 저장소가 바뀐 시각을 적음
	}
}
void AMockFactoryFeed::SendAgv(EAgvMotion Motion, int32 LastIndex, int32 NextStopIndex, EPositionSource
	PositionSource)
{
	UFactoryStateSubsystem* Store = GetStore();
	if (!Store || !StationIds.IsValidIndex(LastIndex) || !StationIds.IsValidIndex(NextStopIndex))
	{
		return;
	}
	if (IsAgvFromRelay(this, AgvId))
	{
		return; // 실습 07: AGV 값은 중계(pose)가 넣는 중
	}
	FAgvState Update;
	Update.AgvId = AgvId;
	Update.Motion = Motion;
	Update.LastStationId = StationIds[LastIndex];
	Update.NextStationId = StationIds[NextStopIndex];
	// wa: 서 있으면 그 자리 번호(순서 = 0~5), 이동 중이면 없음
	Update.WaitAt = (Motion == EAgvMotion::Stopped) ? LastIndex : -1;
	Update.Mode = AgvMode;
	Update.BatteryLevel = BatteryLevel;
	// 3셀 예시 문턱(v0.2 4절)보다 조금 높은 정지 전압
	static const float VoltByLevel[] = { 0.0f, 10.2f, 10.6f, 11.0f, 11.4f, 11.8f };
	Update.BatteryVolt = VoltByLevel[FMath::Clamp(BatteryLevel, 0, 5)];
	Update.PositionSource = PositionSource;
	Update.CarrierBodyId = CurrentBody();
	Update.Source = EDataSource::Simulated;
	LastMotion = Motion;
	LastSentIndex = LastIndex;
	LastSentNext = NextStopIndex;
	Store->ApplyAgvUpdate(Update);
}
void AMockFactoryFeed::SendHeartbeats()
{
	UFactoryStateSubsystem* Store = GetStore();
	if (!Store)
	{
		return;
	}
	for (const FName& Id : StationIds)
	{
		if (!CutStations.Contains(Id))
		{
			Store->ReceiveHeartbeat(Id);
		}
	}
	if (!IsAgvFromRelay(this, AgvId))
	{
		Store->ReceiveAgvHeartbeat(AgvId); // 실습 07: 중계가 넣는 중이면 AGV 연결은 pose가 정함
	}
}
void AMockFactoryFeed::Schedule(float Seconds)
{
	GetWorldTimerManager().SetTimer(
		ScenarioTimer, this, &AMockFactoryFeed::StepScenario, Seconds, false);
}
void AMockFactoryFeed::StepScenario()
{
	if (!bAutoScenario || StationIds.Num() == 0)
	{
		return;
	}
	const FName Station = StationIds[StopIndex];
	const bool bAtLoad = (StopIndex == 0);
	switch (Phase)
	{
	case 0: // AGV가 여기 서서 RFID를 읽음. 허가 대기
		Send(Station, EOperationState::Waiting, CurrentBody());
		Phase = 1;
		Schedule(1.0f);
		break;
	case 1: // 허가: 작업 (LOAD에서는 차체 싣기)
		Send(Station, EOperationState::Working, CurrentBody());
		Phase = 2;
		Schedule(bAtLoad ? LoadSeconds : WorkSeconds);
		break;
	case 2: // 작업 완료
		Send(Station, EOperationState::Complete, CurrentBody());
		Phase = 3;
		Schedule(1.0f);
		break;
	case 3: // AGV가 다음 정지 지점으로 출발 (이제 위치는 추정)
	{
		Send(Station, EOperationState::Idle, NAME_None);
		const int32 Next = NextIndex(StopIndex);
		SendAgv(EAgvMotion::Moving, StopIndex, Next, EPositionSource::Estimated);
		const float Travel = TravelSeconds(StopIndex, Next);
		StopIndex = Next;
		Phase = 4;
		Schedule(Travel);
		break;
	}
	default: // 도착: 현장이 정차를 확인
		if (StopIndex == 0)
		{
			BodyCounter++; // LOAD로 돌아옴: 다음 차체를 실음
			if (bDrainBattery && BatteryLevel > 1)
			{
				BatteryLevel--; // 한 바퀴마다 한 칸 (줄어들기만 함)
			}
		}
		SendAgv(EAgvMotion::Stopped, StopIndex, NextIndex(StopIndex), EPositionSource::StationConfirmed);
		Phase = 0;
		Schedule(0.3f);
		break;
	}
}
void AMockFactoryFeed::InjectOperation(FName StationId, EOperationState Operation)
{
	Send(StationId, Operation, NAME_None);
}
void AMockFactoryFeed::SetStationLinkCut(FName StationId, bool bCut)
{
	if (bCut)
	{
		CutStations.Add(StationId);
	}
	else
	{
		CutStations.Remove(StationId);
	}
}
bool AMockFactoryFeed::IsStationLinkCut(FName StationId) const
{
	return CutStations.Contains(StationId);
}
void AMockFactoryFeed::SetAgvMode(EAgvMode NewMode)
{
	AgvMode = NewMode;
	const EPositionSource Pos = (LastMotion == EAgvMotion::Moving)
		? EPositionSource::Estimated : EPositionSource::StationConfirmed;
	SendAgv(LastMotion, LastSentIndex, LastSentNext, Pos);
}
void AMockFactoryFeed::SetAutoScenario(bool bEnabled)
{
	bAutoScenario = bEnabled;
	if (bEnabled)
	{
		if (!GetWorldTimerManager().IsTimerActive(ScenarioTimer))
		{
			Schedule(1.0f);
		}
	}
	else
	{
		GetWorldTimerManager().ClearTimer(ScenarioTimer);
	}
}