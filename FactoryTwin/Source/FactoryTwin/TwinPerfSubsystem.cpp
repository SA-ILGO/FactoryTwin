// Fill out your copyright notice in the Description page of Project Settings.

#include "TwinPerfSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"

// ---------------- 콘솔 변수·명령 ----------------

static TAutoConsoleVariable<int32> CVarTwinUiOptimized(
	TEXT("twin.ui.optimized"), 1,
	TEXT("1 = 바뀐 것만 갱신, 0 = 전부 다시 그림. 비교용."),
	ECVF_Default);

static TAutoConsoleVariable<int32> CVarTwinPerfHud(
	TEXT("twin.perf.hud"), 0,
	TEXT("1 = 1초마다 화면 왼쪽 위에 카운터 표시"),
	ECVF_Default);

static FAutoConsoleCommandWithWorld GTwinPerfStartCommand(
	TEXT("twin.perf.start"),
	TEXT("화면 갱신 카운터 기록 시작"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (UTwinPerfSubsystem* Perf = UTwinPerfSubsystem::Get(World))
		{
			Perf->StartRecording();
		}
	}));

static FAutoConsoleCommandWithWorld GTwinPerfStopCommand(
	TEXT("twin.perf.stop"),
	TEXT("기록을 멈추고 초당 평균을 로그와 Saved/TwinPerf/*.csv 로 남김"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (UTwinPerfSubsystem* Perf = UTwinPerfSubsystem::Get(World))
		{
			Perf->StopRecording();
		}
	}));

namespace
{
	// CSV·로그에 쓰는 이름 (ETwinPerfCounter 순서와 같게)
	const TCHAR* const CounterKeys[] =
	{
		TEXT("DetailRefresh"),
		TEXT("DetailRowCreated"),
		TEXT("DetailTextSet"),
		TEXT("StoreBroadcast"),
		TEXT("StoreSkipped"),
		TEXT("StripRefresh"),
		TEXT("BadgeRefresh"),
	};

	// 화면 표시용 짧은 이름
	const TCHAR* const CounterShort[] =
	{
		TEXT("상세갱신"),
		TEXT("줄생성"),
		TEXT("글자변경"),
		TEXT("방송"),
		TEXT("건너뜀"),
		TEXT("스트립"),
		TEXT("배지"),
	};

	static_assert(UE_ARRAY_COUNT(CounterKeys) == static_cast<int32>(ETwinPerfCounter::Count), "CounterKeys 개수를 enum과 맞추세요");
	static_assert(UE_ARRAY_COUNT(CounterShort) == static_cast<int32>(ETwinPerfCounter::Count), "CounterShort 개수를 enum과 맞추세요");

	constexpr int32 HudMessageKey = 9105;
}

// ---------------- 생명 주기 ----------------

void UTwinPerfSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bReady = true;
}

void UTwinPerfSubsystem::Deinitialize()
{
	bReady = false;
	bRecording = false;
	Super::Deinitialize();
}

TStatId UTwinPerfSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UTwinPerfSubsystem, STATGROUP_Tickables);
}

// ---------------- 바깥에서 부르는 함수 ----------------

UTwinPerfSubsystem* UTwinPerfSubsystem::Get(const UObject* WorldContextObject)
{
	const UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContextObject);
	return GameInstance ? GameInstance->GetSubsystem<UTwinPerfSubsystem>() : nullptr;
}

void UTwinPerfSubsystem::TwinCount(const UObject* WorldContextObject, ETwinPerfCounter Counter, int32 Amount)
{
	if (UTwinPerfSubsystem* Perf = Get(WorldContextObject))
	{
		Perf->Add(Counter, Amount);
	}
}

void UTwinPerfSubsystem::AddUiTime(const UObject* WorldContextObject, double Seconds)
{
	if (UTwinPerfSubsystem* Perf = Get(WorldContextObject))
	{
		Perf->UiSecondsThisSecond += FMath::Max(0.0, Seconds);
	}
}

bool UTwinPerfSubsystem::IsUiOptimized()
{
	return CVarTwinUiOptimized.GetValueOnGameThread() != 0;
}

void UTwinPerfSubsystem::Add(ETwinPerfCounter Counter, int32 Amount)
{
	const int32 Index = static_cast<int32>(Counter);
	if (Index >= 0 && Index < NumCounters)
	{
		ThisSecond[Index] += Amount;
	}
}

// ---------------- 1초 묶음 ----------------

void UTwinPerfSubsystem::Tick(float DeltaTime)
{
	const double FrameMs = DeltaTime * 1000.0;
	++FramesThisSecond;
	FrameMsThisSecond += FrameMs;
	if (bRecording)
	{
		RecordedMaxFrameMs = FMath::Max(RecordedMaxFrameMs, FrameMs);
	}

	SecondElapsed += DeltaTime;
	if (SecondElapsed >= 1.0)
	{
		SecondElapsed = FMath::Fmod(SecondElapsed, 1.0);
		FlushSecond();
	}
}

void UTwinPerfSubsystem::FlushSecond()
{
	if (bRecording)
	{
		for (int32 i = 0; i < NumCounters; ++i)
		{
			Recorded[i] += ThisSecond[i];
		}
		RecordedUiSeconds += UiSecondsThisSecond;
		RecordedFrames += FramesThisSecond;
		RecordedFrameMs += FrameMsThisSecond;
		++RecordedSeconds;
	}

	if (CVarTwinPerfHud.GetValueOnGameThread() != 0 && GEngine)
	{
		FString Line = FString::Printf(TEXT("[Twin %s%s] "),
			IsUiOptimized() ? TEXT("1(바뀐 것만)") : TEXT("0(모두 변경)"),
			bRecording ? *FString::Printf(TEXT(" · 기록 %d초"), RecordedSeconds) : TEXT(""));
		for (int32 i = 0; i < NumCounters; ++i)
		{
			Line += FString::Printf(TEXT("%s %d · "), CounterShort[i], ThisSecond[i]);
		}
		Line += FString::Printf(TEXT("UI %.3fms/s · 프레임 %.1fms"),
			UiSecondsThisSecond * 1000.0,
			FramesThisSecond > 0 ? FrameMsThisSecond / FramesThisSecond : 0.0);
		GEngine->AddOnScreenDebugMessage(HudMessageKey, 1.5f, FColor::Cyan, Line);
	}

	for (int32 i = 0; i < NumCounters; ++i)
	{
		ThisSecond[i] = 0;
	}
	UiSecondsThisSecond = 0.0;
	FramesThisSecond = 0;
	FrameMsThisSecond = 0.0;
}

// ---------------- 기록 시작·끝 ----------------

void UTwinPerfSubsystem::StartRecording()
{
	for (int32 i = 0; i < NumCounters; ++i)
	{
		ThisSecond[i] = 0;
		Recorded[i] = 0;
	}
	UiSecondsThisSecond = 0.0;
	FramesThisSecond = 0;
	FrameMsThisSecond = 0.0;
	SecondElapsed = 0.0;
	RecordedSeconds = 0;
	RecordedUiSeconds = 0.0;
	RecordedFrames = 0;
	RecordedFrameMs = 0.0;
	RecordedMaxFrameMs = 0.0;
	bRecordedOptimized = IsUiOptimized();
	bRecording = true;

	const FString Message = FString::Printf(TEXT("[TwinPerf] 기록 시작 · twin.ui.optimized=%d"), bRecordedOptimized ? 1 : 0);
	UE_LOG(LogTemp, Display, TEXT("%s"), *Message);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(HudMessageKey + 1, 3.0f, FColor::Green, Message);
	}
}

void UTwinPerfSubsystem::StopRecording()
{
	if (!bRecording)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TwinPerf] 기록 중이 아닙니다. 먼저 twin.perf.start"));
		return;
	}
	bRecording = false;

	const double Seconds = FMath::Max(RecordedSeconds, 1);
	TArray<FString> Lines;
	TArray<FString> Csv;
	Csv.Add(TEXT("metric,total,per_second"));
	Lines.Add(FString::Printf(TEXT("[TwinPerf] %d초 기록 · twin.ui.optimized=%d"), RecordedSeconds, bRecordedOptimized ? 1 : 0));

	for (int32 i = 0; i < NumCounters; ++i)
	{
		const double PerSecond = Recorded[i] / Seconds;
		Lines.Add(FString::Printf(TEXT("  %-18s 합계 %8lld · 초당 %8.2f"), CounterKeys[i], Recorded[i], PerSecond));
		Csv.Add(FString::Printf(TEXT("%s,%lld,%.3f"), CounterKeys[i], Recorded[i], PerSecond));
	}

	const double UiMsPerSecond = RecordedUiSeconds * 1000.0 / Seconds;
	const double FrameMsAvg = RecordedFrames > 0 ? RecordedFrameMs / RecordedFrames : 0.0;
	Lines.Add(FString::Printf(TEXT("  UI 갱신 시간 초당 %.3f ms"), UiMsPerSecond));
	Lines.Add(FString::Printf(TEXT("  프레임 시간 평균 %.2f ms · 최대 %.2f ms"), FrameMsAvg, RecordedMaxFrameMs));
	Csv.Add(FString::Printf(TEXT("UiMs,%.4f,%.4f"), RecordedUiSeconds * 1000.0, UiMsPerSecond));
	Csv.Add(FString::Printf(TEXT("FrameMsAvg,,%.3f"), FrameMsAvg));
	Csv.Add(FString::Printf(TEXT("FrameMsMax,,%.3f"), RecordedMaxFrameMs));
	Csv.Add(FString::Printf(TEXT("Seconds,%d,"), RecordedSeconds));
	Csv.Add(FString::Printf(TEXT("Optimized,%d,"), bRecordedOptimized ? 1 : 0));

	for (const FString& Line : Lines)
	{
		UE_LOG(LogTemp, Display, TEXT("%s"), *Line);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(HudMessageKey + 2, 15.0f, FColor::Yellow, FString::Join(Lines, TEXT("\n")));
	}

	// Saved/TwinPerf/perf_20261207_141530_opt1.csv
	const FString Dir = FPaths::ProjectSavedDir() / TEXT("TwinPerf");
	IFileManager::Get().MakeDirectory(*Dir, true);
	const FString FileName = FString::Printf(TEXT("perf_%s_opt%d.csv"),
		*FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")), bRecordedOptimized ? 1 : 0);
	const FString Path = Dir / FileName;
	if (FFileHelper::SaveStringToFile(FString::Join(Csv, TEXT("\n")), *Path, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogTemp, Display, TEXT("[TwinPerf] 저장: %s"), *FPaths::ConvertRelativePathToFull(Path));
	}
}
