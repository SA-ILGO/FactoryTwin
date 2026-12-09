// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "HttpFwd.h"
#include "FactoryTypes.h"
#include "FactoryApiSubsystem.generated.h"

class FJsonObject;
class FJsonValue;
class UFactoryStateSubsystem;

// 서버 끊김 상태가 바뀌었을 때 (true = 끊김, false = 다시 받는 중)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnServerLostChanged, bool, bLost);

// 실습 06: Spring 서버의 GET /state 를 0.5초마다 받아 저장소에 넣는다.
// - 앞 요청이 끝나기 전에는 다음 요청을 보내지 않는다 (겹침 방지)
// - 받은 값은 저장소의 ApplyStationUpdate / ApplyAgvUpdate 로만 넣는다
//   (05의 "같은 값이면 방송하지 않기" 덕분에 통째로 받아도 바뀐 대상만 다시 그림)
// - 마지막 성공에서 ServerLostSeconds(2초)가 지나면 "서버 끊김"을 알린다
// 설정은 Config/DefaultGame.ini 의 [/Script/FactoryTwin.FactoryApiSubsystem]
UCLASS(Config = Game)
class FACTORYTWIN_API UFactoryApiSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// True면 서버에서 받고 Mock은 쉰다. False면 지금까지처럼 Mock
	UPROPERTY(Config, EditAnywhere, Category = "Twin|Api")
	bool bEnabled = false;

	// 예: http://127.0.0.1:8080  (끝에 / 없이). 요청 주소 = BaseUrl + "/state"
	UPROPERTY(Config, EditAnywhere, Category = "Twin|Api")
	FString BaseUrl = TEXT("http://127.0.0.1:8080");

	UPROPERTY(Config, EditAnywhere, Category = "Twin|Api")
	float PollSeconds = 0.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Twin|Api")
	float TimeoutSeconds = 1.0f;

	// v0.2 6절: 서버 응답이 2초 없으면 "서버 끊김"
	UPROPERTY(Config, EditAnywhere, Category = "Twin|Api")
	float ServerLostSeconds = 2.0f;

	UFUNCTION(BlueprintPure, Category = "Twin|Api")
	bool IsEnabled() const { return bEnabled; }

	// 마지막 응답에서 2초가 지났으면 true (한 번도 못 받았으면 시작 후 2초부터 true)
	UFUNCTION(BlueprintPure, Category = "Twin|Api")
	bool IsServerLost() const { return bServerLost; }

	// 한 번이라도 응답을 받았는지 (상태바 "연결 중…" 표시용)
	UFUNCTION(BlueprintPure, Category = "Twin|Api")
	bool HasEverReceived() const { return LastSuccessSeconds > 0.0; }

	// 마지막으로 성공한 응답을 받은 시각 (FPlatformTime 기준). 받은 적 없으면 0
	UFUNCTION(BlueprintPure, Category = "Twin|Api")
	double GetLastSuccessSeconds() const { return LastSuccessSeconds; }

	// 받은 /state의 run_id. 받은 적 없거나 null이면 -1
	UFUNCTION(BlueprintPure, Category = "Twin|Api")
	int32 GetRunId() const { return RunId; }

	UPROPERTY(BlueprintAssignable, Category = "Twin|Api")
	FOnServerLostChanged OnServerLostChanged;

	static UFactoryApiSubsystem* Get(const UObject* WorldContextObject);

private:
	FTSTicker::FDelegateHandle TickerHandle;
	FHttpRequestPtr InFlight; // 지금 보내 놓고 답을 기다리는 요청 (없으면 비어 있음)

	double StartSeconds = 0.0;
	double NextPollSeconds = 0.0;
	double LastSuccessSeconds = 0.0;
	bool bServerLost = false;
	int32 FailCount = 0;
	int32 RunId = -1;

	// 모르는 값(st·lamp 글자)을 받았을 때 로그를 한 번만 남기려고
	TSet<FString> Warned;

	bool Tick(float DeltaTime);
	void SendPoll();
	void HandleResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);
	void SetServerLost(bool bLost);
	void WarnOnce(const FString& What);

	bool ParseState(const FString& Body);
	void ParseStation(UFactoryStateSubsystem& Store, const TSharedPtr<FJsonObject>& Json);
	// 실습 08: bHasBodies면 CarrierBodyId(적재 차체)도 /state bodies에서 정해 넣는다
	void ParseAgv(UFactoryStateSubsystem& Store, const TSharedPtr<FJsonObject>& Json, bool bHasBodies, FName CarrierBodyId);
	// 실습 08: bodies → 저장소. 실린 차체(state RUN)를 돌려준다
	FName ParseBodies(UFactoryStateSubsystem& Store, const TArray<TSharedPtr<FJsonValue>>& Bodies);
	// 실습 08: faults → 알림
	void ParseFaults(const TArray<TSharedPtr<FJsonValue>>& Faults);
};
