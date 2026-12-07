// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "FactoryTypes.generated.h"

UENUM(BlueprintType)
enum class EOperationState : uint8
{
	Idle		UMETA(DisplayName = "IDLE"),
	Working		UMETA(DisplayName = "WORK"),
	Waiting		UMETA(DisplayName = "WAIT"),
	Complete	UMETA(DisplayName = "DONE"),
	Error		UMETA(DisplayName = "FAULT")
};

// 공정 램프 
UENUM(BlueprintType)
enum class ELampState : uint8
{
	Unknown		UMETA(DisplayName = "-"),
	Off			UMETA(DisplayName = "0"),
	YellowBlink UMETA(DisplayName = "Yb"),
	Green		UMETA(DisplayName = "G"),
	Red			UMETA(DisplayName = "R"),
	RedBlink	UMETA(DisplayName = "Rb")
};

// AGV 운전 방식 
UENUM(BlueprintType)
enum class EAgvMode : uint8
{
	Unknown UMETA(DisplayName = "-"),
	Auto	UMETA(DisplayName = "AUTO"),
	Manual  UMETA(DisplayName = "MANUAL")
};

UENUM(BlueprintType)
enum class EDataFreshness : uint8
{
	Online,
	Stale,
	Offline
};

UENUM(BlueprintType)
enum class EDataSource : uint8
{
	Confirmed,
	Observed,
	Estimated,
	Simulated
};

UENUM(BlueprintType)
enum class EAgvMotion : uint8
{
	Stopped,
	Moving
};

UENUM(BlueprintType)
enum class EPositionSource : uint8 // AGV 위치 근거
{ 
	StationConfirmed, // 정지 지점(RFID)
	Estimated // 추정값
};

USTRUCT(BlueprintType)
struct FStationState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	FName StationId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	EOperationState Operation = EOperationState::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	ELampState Lamp = ELampState::Unknown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	FName JobId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	FName BodyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	EDataSource Source = EDataSource::Simulated;

	// 지금 상태(Operation)가 된 시각 (FPlatformTime 기준).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	double StateSinceSeconds = 0.0;

	// 실습 06: 데이터 공급자가 알려 준 연결 (v0.2 link, Pi5가 판정). Mock은 늘 Online.
	// 저장소는 이 값과 "받은 지 몇 초"를 함께 보고 둘 중 나쁜 쪽을 Connection으로 둔다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	EDataFreshness SourceLink = EDataFreshness::Online;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Factory")
	EDataFreshness Connection = EDataFreshness::Offline;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Factory")
	double LastReceivedSeconds = 0.0;
};

USTRUCT(BlueprintType)
struct FAgvState 
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	FName AgvId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	EAgvMotion Motion = EAgvMotion::Stopped;

	// Last stop confirmed by the field
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	FName LastStationId;

	// Where it is heading (or will head next)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	FName NextStationId;

	// wa: 기다리는 자리 번호 (노랑 0, P1 1 ... 검사 5). -1 = 없음(null)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	int32 WaitAt = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	EAgvMode Mode = EAgvMode::Unknown;

	// v0.2 batLv (1~5). 0 = 모름(null)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	int32 BatteryLevel = 0;

	// v0.2 batV (정지 중 10초 평균 전압). 0 이하 = 모름(null)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	float BatteryVolt = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	EPositionSource PositionSource = EPositionSource::StationConfirmed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	FName CarrierBodyId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	EDataSource Source = EDataSource::Simulated;

	// Set by the store, not by data sources
	// 실습 06: 데이터 공급자가 알려 준 연결 (v0.2 link, Pi5가 판정). Mock은 늘 Online.
	// 저장소는 이 값과 "받은 지 몇 초"를 함께 보고 둘 중 나쁜 쪽을 Connection으로 둔다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	EDataFreshness SourceLink = EDataFreshness::Online;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Factory")
	EDataFreshness Connection = EDataFreshness::Offline;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Factory")
	double LastReceivedSeconds = 0.0;

};

// 천장 웹캠이 잰 AGV 위치 (v0.2 agv/1/cam: seq, x, y, yaw, ok).
// 10Hz로 오므로 FAgvState와 따로 두고, 저장소의 일반 방송(OnAgvChanged)을 거치지 않는다.
USTRUCT(BlueprintType)
struct FAgvPose
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	FName AgvId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	int32 Seq = 0;

	// 맵 좌표 (mm). 원점 = 기준 마커 id 0 모서리, x 오른쪽, y 위쪽
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	float XMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	float YMm = 0.0f;

	// +x가 0도, 반시계가 +
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	float YawDeg = 0.0f;

	// ok: 이번 프레임에 마커가 보였는지. false면 X/Y/Yaw는 마지막으로 보인 값 그대로
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Factory")
	bool bValid = false;

	// 저장소가 적는 값
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Factory")
	double LastReceivedSeconds = 0.0;

	// 마지막으로 ok:1을 받은 시각. 1초 넘게 지나면 "위치 확인 안 됨"
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Factory")
	double LastValidSeconds = 0.0;
};


namespace FactoryModel
{
	// 모델 배율. 가져온 크기 그대로
	constexpr float Scale = 1.0f;

	// 배치도 좌표(실측 cm) → 언리얼 좌표 배율 (556.17 / 142)
	constexpr float MapToWorld = 3.917f;

	// 모델 원점(매트 중앙)의 언리얼 좌표
	inline FVector Origin() { return FVector(71.0f, 69.5f, 0.0f) * MapToWorld; }

	// AGV 모델은 앞이 -Y라서, 진행 방향 +X로 돌리는 각도
	constexpr float AgvYaw = 90.0f;
}

// 정지 지점 정의 한 줄 (DataTable DA_StationDefs의 행 구조)
// 행 이름 = StationId (LOAD, P1, P2, P3, P4, INSP). 서버 데이터가 아니라 맵에 딸린 값
USTRUCT(BlueprintType)
struct FStationDefRow : public FTableRowBase
{
	GENERATED_BODY()

	//  한 바퀴 순서 (출발 0 ~ 검사 5)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factory")
	int32 Order = 0;

	// 화면에 쓰는 이름 (예: P2 차체)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factory")
	FText DisplayName;

	// 실물 구역색 (목록의 작은 칩에만 씀)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factory")
	FLinearColor ZoneColor = FLinearColor::White;
};

// 상세 패널 한 줄 (항목 이름 + 값)
USTRUCT(BlueprintType)
struct FTwinDetailRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Twin")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Twin")
	FText Value;

	// 값 글자색. 상태 값은 상태색, 나머지는 기본 검정
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Twin")
	FLinearColor ValueColor = FLinearColor(0.06f, 0.09f, 0.16f, 1.0f);
};

/**
 * 
 */
class FACTORYTWIN_API FactoryTypes
{
public:
	FactoryTypes();
	~FactoryTypes();
};
