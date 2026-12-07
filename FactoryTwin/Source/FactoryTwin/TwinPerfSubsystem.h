// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Stats/Stats.h"
#include "TwinPerfSubsystem.generated.h"

DECLARE_STATS_GROUP(TEXT("Twin"), STATGROUP_Twin, STATCAT_Advanced);

// 무엇을 셀지. 값을 더할 때는 Count 바로 위에 붙이고, .cpp의 CounterKeys·CounterShort에도 더한다
UENUM(BlueprintType)
enum class ETwinPerfCounter : uint8
{
	DetailRefresh,    // 상세 패널 Refresh 호출 수
	DetailRowCreated, // 상세 패널 줄 위젯을 새로 만든 수
	DetailTextSet,    // 상세 패널에서 글자·색을 실제로 바꾼 수
	StoreBroadcast,   // 저장소가 방송한 수
	StoreSkipped,     // 같은 값이라 방송을 건너뛴 수
	StripRefresh,     // 공정 흐름 스트립 칸 갱신 수
	BadgeRefresh,     // 월드 배지 갱신 수
	Count UMETA(Hidden)
};

// 화면 갱신 비용을 세는 곳 하나.
// - 위젯·저장소는 TwinCount()로 횟수를, AddUiTime()으로 걸린 시간을 알린다.
// - 1초마다 묶어서 화면(twin.perf.hud 1)에 보여 주고,
// - twin.perf.start ~ twin.perf.stop 사이를 평균 내어 로그와 CSV로 남긴다.
UCLASS()
class FACTORYTWIN_API UTwinPerfSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- FTickableGameObject ----
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return bReady; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Conditional; }

	// 횟수 더하기 (블루프린트에서도 부를 수 있음)
	UFUNCTION(BlueprintCallable, Category = "Twin|Perf", meta = (WorldContext = "WorldContextObject", AdvancedDisplay = "Amount"))
	static void TwinCount(const UObject* WorldContextObject, ETwinPerfCounter Counter, int32 Amount = 1);

	// 화면 갱신에 쓴 시간 더하기 (초 단위)
	static void AddUiTime(const UObject* WorldContextObject, double Seconds);

	// twin.ui.optimized 값. 1 = 바뀐 부분만 변경, 0 = 모두 변경
	UFUNCTION(BlueprintPure, Category = "Twin|Perf")
	static bool IsUiOptimized();

	static UTwinPerfSubsystem* Get(const UObject* WorldContextObject);

	void Add(ETwinPerfCounter Counter, int32 Amount);
	void StartRecording();
	void StopRecording();

private:
	static constexpr int32 NumCounters = static_cast<int32>(ETwinPerfCounter::Count);

	bool bReady = false;

	// 지금 1초 동안 모으는 값
	int32 ThisSecond[NumCounters] = {};
	double UiSecondsThisSecond = 0.0;
	int32 FramesThisSecond = 0;
	double FrameMsThisSecond = 0.0;
	double SecondElapsed = 0.0;

	// twin.perf.start ~ stop 동안 모은 값
	bool bRecording = false;
	bool bRecordedOptimized = true;
	int32 RecordedSeconds = 0;
	int64 Recorded[NumCounters] = {};
	double RecordedUiSeconds = 0.0;
	int64 RecordedFrames = 0;
	double RecordedFrameMs = 0.0;
	double RecordedMaxFrameMs = 0.0;

	void FlushSecond();
};
