// Fill out your copyright notice in the Description page of Project Settings.


#include "FactoryStateSubsystem.h"

// 05-0: 웹캠 없이 위치 경로를 시험하는 콘솔 명령 (Play 중 ` 키)
// twin.pose 412 233 87 → AGV-001, ok:1
// twin.pose 0 0 0 0 → ok:0 (마지막 위치 유지, 1초 뒤 "위치 확인 안 됨")
static FAutoConsoleCommandWithWorldAndArgs GTwinPoseCommand(
	TEXT("twin.pose"),
	TEXT("twin.pose <x_mm> <y_mm> <yaw_deg> [ok=1] : AGV-001 웹캠 위치를 흉내 냄"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		UFactoryStateSubsystem* Store = GameInstance ? GameInstance->GetSubsystem<UFactoryStateSubsystem>() : nullptr;
			
		if (!Store || Args.Num() < 3)
		{
			UE_LOG(LogTemp, Warning, TEXT("사용법: twin.pose <x_mm> <y_mm> <yaw_deg> [ok=1]"));
			return;
		}

		static int32 Seq = 0;
		FAgvPose Pose;
		Pose.AgvId = TEXT("AGV-001");
		Pose.Seq = ++Seq;
		Pose.XMm = FCString::Atof(*Args[0]);
		Pose.YMm = FCString::Atof(*Args[1]);
		Pose.YawDeg = FCString::Atof(*Args[2]);
		Pose.bValid = Args.Num() < 4 || FCString::Atoi(*Args[3]) != 0;
		Store->ApplyAgvPose(Pose);
	}));

namespace
{
	// Works for both FStationState and FAgvState
	template <typename TState>
	void MarkReceived(TState& State)
	{
		State.LastReceivedSeconds = FPlatformTime::Seconds();
		State.Connection = EDataFreshness::Online;
	}
}

// ---------------- Stations ----------------
void UFactoryStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 0.5초 마다 확인
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UFactoryStateSubsystem::CheckFreshness),
		0.5f
	);
}

void UFactoryStateSubsystem::Deinitialize()
{
	FTSTicker::RemoveTicker(TickerHandle);
	Stations.Empty();
	Super::Deinitialize();
}

void UFactoryStateSubsystem::ApplyStationUpdate(const FStationState& Update)
{
	if (Update.StationId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("ApplyStationUpdate: StationId is empty."));
		return;
	}

	const bool bIsNew = !Stations.Contains(Update.StationId);
	FStationState& Stored = Stations.FindOrAdd(Update.StationId);
	const bool bOperationChanged = bIsNew || Stored.Operation != Update.Operation;

	Stored.StationId = Update.StationId;
	Stored.Operation = Update.Operation;
	Stored.Lamp = Update.Lamp;
	Stored.JobId = Update.JobId;
	Stored.BodyId = Update.BodyId;
	Stored.Source = Update.Source;

	// 상태가 된 시각: 보낸 쪽이 알려 주면 그 값, 아니면 상태가 바뀐 순간을 저장소가 적음
	if (Update.StateSinceSeconds > 0.0)
	{
		Stored.StateSinceSeconds = Update.StateSinceSeconds;
	}
	else if (bOperationChanged)
	{
		Stored.StateSinceSeconds = FPlatformTime::Seconds();
	}

	MarkReceived(Stored); // 마지막 수신 시간 기록

	// 안전하게 브로드캐스트
	const FStationState Snapshot = Stored;
	OnStationChanged.Broadcast(Snapshot); 
}

void UFactoryStateSubsystem::ReceiveHeartbeat(FName StationId)
{
	FStationState* Stored = Stations.Find(StationId);
	if (!Stored)
	{
		UE_LOG(LogTemp, Warning, TEXT("Heartbeat from unknown station: %s"), *StationId.ToString());
		return;
	}

	const bool bWasOnline = (Stored->Connection == EDataFreshness::Online);
	MarkReceived(*Stored);

	if (!bWasOnline)
	{
		const FStationState Snapshot = *Stored;
		OnStationChanged.Broadcast(Snapshot);
	}
}

bool UFactoryStateSubsystem::GetStationState(FName StationId, FStationState& OutState) const
{
	if (const FStationState* Found = Stations.Find(StationId))
	{
		OutState = *Found;
		return true;
	}
	return false;
}

// ---------------- AGV ----------------

void UFactoryStateSubsystem::ApplyAgvUpdate(const FAgvState& Update)
{
	if (Update.AgvId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("ApplyAgvUpdate: AgvId is empty."));
		return;
	}

	FAgvState& Stored = Agvs.FindOrAdd(Update.AgvId);
	Stored.AgvId = Update.AgvId;
	Stored.Motion = Update.Motion;
	Stored.WaitAt = Update.WaitAt;
	Stored.Mode = Update.Mode;
	Stored.BatteryLevel = Update.BatteryLevel;
	Stored.BatteryVolt = Update.BatteryVolt;
	Stored.LastStationId = Update.LastStationId;
	Stored.NextStationId = Update.NextStationId;
	Stored.PositionSource = Update.PositionSource;
	Stored.CarrierBodyId = Update.CarrierBodyId;
	Stored.Source = Update.Source;
	MarkReceived(Stored);

	const FAgvState Snapshot = Stored;
	OnAgvChanged.Broadcast(Snapshot);
}

void UFactoryStateSubsystem::ReceiveAgvHeartbeat(FName AgvId)
{
	FAgvState* Stored = Agvs.Find(AgvId);
	if (!Stored)
	{
		UE_LOG(LogTemp, Warning, TEXT("Heartbeat from unknown AGV: %s"), *AgvId.ToString());
		return;
	}

	const bool bWasOnline = (Stored->Connection == EDataFreshness::Online);
	MarkReceived(*Stored);

	if (!bWasOnline)
	{
		const FAgvState Snapshot = *Stored;
		OnAgvChanged.Broadcast(Snapshot);
	}
}

bool UFactoryStateSubsystem::GetAgvState(FName AgvId, FAgvState& OutState) const
{
	if (const FAgvState* Found = Agvs.Find(AgvId))
	{
		OutState = *Found;
		return true;
	}
	return false;
}

void UFactoryStateSubsystem::ApplyAgvPose(const FAgvPose& Update)
{
	if (Update.AgvId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("ApplyAgvPose: AgvId is empty."));
		return;
	}

	const double Now = FPlatformTime::Seconds();
	FAgvPose& Stored = AgvPoses.FindOrAdd(Update.AgvId);
	Stored.AgvId = Update.AgvId;
	Stored.Seq = Update.Seq;
	Stored.bValid = Update.bValid;
	Stored.LastReceivedSeconds = Now;

	// v0.2 3절: 마커가 안 보이면(ok:0) 마지막 위치에 멈춰 둔다. 추측해서 움직이지 않는다
	if (Update.bValid)
	{
		Stored.XMm = Update.XMm;
		Stored.YMm = Update.YMm;
		Stored.YawDeg = Update.YawDeg;
		Stored.LastValidSeconds = Now;
	}

	const FAgvPose Snapshot = Stored;
	OnAgvPoseChanged.Broadcast(Snapshot);
}

bool UFactoryStateSubsystem::GetAgvPose(FName AgvId, FAgvPose& OutPose) const
{
	if (const FAgvPose* Found = AgvPoses.Find(AgvId))
	{
		OutPose = *Found;
		return true;
	}
	return false;
}

bool UFactoryStateSubsystem::IsPoseLost(const FAgvPose& Pose)
{
	if (Pose.LastValidSeconds <= 0.0)
	{
		return true; // 한 번도 보인 적 없음
	}
	return FPlatformTime::Seconds() - Pose.LastValidSeconds > PoseLostAfterSeconds;
}

// ---------------- Freshness ----------------

EDataFreshness UFactoryStateSubsystem::ConnectionForAge(double AgeSeconds)
{
	if (AgeSeconds >= OfflineAfterSeconds)
	{
		return EDataFreshness::Offline;
	}
	if (AgeSeconds >= StaleAfterSeconds)
	{
		return EDataFreshness::Stale;
	}

	return EDataFreshness::Online;
}

bool UFactoryStateSubsystem::CheckFreshness(float DeltaTime)
{
	const double Now = FPlatformTime::Seconds();

	TArray<FStationState> ChangedStations;
	for (TPair<FName, FStationState>& Pair : Stations)
	{
		FStationState& State = Pair.Value;
		const EDataFreshness Next = ConnectionForAge(Now - State.LastReceivedSeconds);

		if (Next != State.Connection)
		{
			State.Connection = Next;
			ChangedStations.Add(State);
		}
	}

	TArray<FAgvState> ChangedAgvs;
	for (TPair<FName, FAgvState>& Pair : Agvs)
	{
		FAgvState& State = Pair.Value;
		const EDataFreshness Next = ConnectionForAge(Now - State.LastReceivedSeconds);

		if (Next != State.Connection)
		{
			State.Connection = Next;
			ChangedAgvs.Add(State);
		}
	}

	for (const FStationState& State : ChangedStations)
	{
		OnStationChanged.Broadcast(State);
	}

	for (const FAgvState& State : ChangedAgvs)
	{
		OnAgvChanged.Broadcast(State);
	}

	return true; // keep ticking
}

// ---------------- Display helpers ----------------

FText UFactoryStateSubsystem::GetOperationLabel(EOperationState Operation)
{
	switch (Operation)
	{
	case EOperationState::Working:
		return NSLOCTEXT("Factory", "OpWorking", "WORK");

	case EOperationState::Waiting:
		return NSLOCTEXT("Factory", "OpWaiting", "WAIT");

	case EOperationState::Complete:
		return NSLOCTEXT("Factory", "OpComplete", "DONE");

	case EOperationState::Error:
		return NSLOCTEXT("Factory", "OpError", "FAULT");

	default:
		return NSLOCTEXT("Factory", "OpIdle", "IDLE");
	}
}

FText UFactoryStateSubsystem::GetConnectionLabel(EDataFreshness Connection)
{
	switch (Connection)
	{
	case EDataFreshness::Online: return NSLOCTEXT("Factory", "ConnOnline", "ONLINE");
	case EDataFreshness::Stale: return NSLOCTEXT("Factory", "ConnStale", "STALE");
	default: return NSLOCTEXT("Factory", "ConnOffline", "OFFLINE");
	}
}

FText UFactoryStateSubsystem::GetSourceLabel(EDataSource Source)
{
	switch (Source)
	{
	case EDataSource::Confirmed: return NSLOCTEXT("Factory", "SrcConfirmed", "CONFIRMED");
	case EDataSource::Observed: return NSLOCTEXT("Factory", "SrcObserved", "OBSERVED");
	case EDataSource::Estimated: return NSLOCTEXT("Factory", "SrcEstimated", "ESTIMATED");
	default: return NSLOCTEXT("Factory", "SrcSimulated", "SIMULATED");
	}
}

FLinearColor UFactoryStateSubsystem::GetDisplayColor(const FStationState& State)
{
	if (State.Connection == EDataFreshness::Offline)
	{
		return FLinearColor(0.08f, 0.08f, 0.09f, 1.0f);
	}

	FLinearColor Base;
	switch (State.Operation)
	{
	case EOperationState::Working: Base = FLinearColor(0.10f, 0.55f, 0.95f, 1.0f); break;
	case EOperationState::Waiting: Base = FLinearColor(0.55f, 0.60f, 0.68f, 1.0f); break;
	case EOperationState::Complete: Base = FLinearColor(0.05f, 0.80f, 0.40f, 1.0f); break;
	case EOperationState::Error: Base = FLinearColor(1.00f, 0.08f, 0.15f, 1.0f); break;
	default: Base = FLinearColor(0.35f, 0.45f, 0.55f, 1.0f); break;
	}

	if (State.Connection == EDataFreshness::Stale)
	{
		// Keep the last state but dimmed
		return FLinearColor(Base.R * 0.35f, Base.G * 0.35f, Base.B * 0.35f, 1.0f);
	}

	return Base;
}

namespace
{
	const FLinearColor LampDark(0.08f, 0.08f, 0.09f, 1.0f);     // 꺼짐 · 끊김
	const FLinearColor LampUnknown(0.20f, 0.21f, 0.23f, 1.0f);  // 아직 못 받음
	const FLinearColor LampYellow(1.00f, 0.75f, 0.05f, 1.0f);
	const FLinearColor LampGreen(0.05f, 0.80f, 0.40f, 1.0f);
	const FLinearColor LampRed(1.00f, 0.08f, 0.15f, 1.0f);
}

FText UFactoryStateSubsystem::GetLampLabel(ELampState Lamp)
{
	switch (Lamp)
	{
	case ELampState::Off:         return NSLOCTEXT("Factory", "LampOff", "0 꺼짐");
	case ELampState::YellowBlink: return NSLOCTEXT("Factory", "LampYb", "Yb 노랑 깜빡임");
	case ELampState::Green:       return NSLOCTEXT("Factory", "LampG", "G 초록");
	case ELampState::Red:         return NSLOCTEXT("Factory", "LampR", "R 빨강");
	case ELampState::RedBlink:    return NSLOCTEXT("Factory", "LampRb", "Rb 빨강 깜빡임");
	default:                      return NSLOCTEXT("Factory", "LampUnknown", "–");
	}
}

bool UFactoryStateSubsystem::IsLampBlinking(ELampState Lamp)
{
	return Lamp == ELampState::YellowBlink || Lamp == ELampState::RedBlink;
}

FLinearColor UFactoryStateSubsystem::GetLampColor(const FStationState& State, bool bBlinkOn)
{
	// 끊기면 현장 LED를 알 수 없으므로 어둡게 (v0.2: 공정 끊김 = 회색)
	if (State.Connection == EDataFreshness::Offline)
	{
		return LampDark;
	}

	FLinearColor Base;
	switch (State.Lamp)
	{
		case ELampState::Off: Base = LampDark; break;
		case ELampState::YellowBlink: Base = bBlinkOn ? LampYellow : LampDark; break;
		case ELampState::Green: Base = LampGreen; break;
		case ELampState::Red: Base = LampRed; break;
		case ELampState::RedBlink: Base = bBlinkOn ? LampRed : LampDark; break;
		default: Base = LampUnknown; break;
	}

	if (State.Connection == EDataFreshness::Stale)
	{
		// 마지막 값은 남기되 흐리게
		return FLinearColor(Base.R * 0.35f, Base.G * 0.35f, Base.B * 0.35f, 1.0f);
	}

	return Base;
}

FText UFactoryStateSubsystem::GetAgvModeLabel(EAgvMode Mode)
{
	switch (Mode)
	{
	case EAgvMode::Auto:   return NSLOCTEXT("Factory", "ModeAuto", "자동");
	case EAgvMode::Manual: return NSLOCTEXT("Factory", "ModeManual", "수동");
	default:               return NSLOCTEXT("Factory", "ModeUnknown", "–");
	}
}

FText UFactoryStateSubsystem::GetAgvMotionLabel(EAgvMotion Motion)
{
	return Motion == EAgvMotion::Moving
		? NSLOCTEXT("Factory", "AgvMoving", "MOVING")
		: NSLOCTEXT("Factory", "AgvStopped", "STOPPED");
}

FText UFactoryStateSubsystem::GetPositionSourceLabel(EPositionSource Source)
{
	return Source == EPositionSource::Estimated
		? NSLOCTEXT("Factory", "PosEstimated", "ESTIMATED")
		: NSLOCTEXT("Factory", "PosConfirmed", "STATION_CONFIRMED");
}

TArray<FAgvState> UFactoryStateSubsystem::GetAllAgvs() const
{
	TArray<FAgvState> Result;
	Agvs.GenerateValueArray(Result);
	return Result;
}

double UFactoryStateSubsystem::GetLatestReceivedSeconds() const
{
	double Latest = 0.0;
	for (const TPair<FName, FStationState>& Pair : Stations)
	{
		Latest = FMath::Max(Latest, Pair.Value.LastReceivedSeconds);
	}
	for (const TPair<FName, FAgvState>& Pair : Agvs)
	{
		Latest = FMath::Max(Latest, Pair.Value.LastReceivedSeconds);
	}
	return Latest;
}