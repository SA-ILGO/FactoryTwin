// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "FactoryTypes.h"
#include "FactoryStateSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStationChanged, const FStationState&, State);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAgvChanged, const FAgvState&, State);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAgvPoseChanged, const FAgvPose&, State);
// 어느 대상이 바뀌었는지 ID만 알리는 방송
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEntityIdChanged, FName, Id);
// 실습 08: 차체 목록에 들어오거나 빠진 차체가 있을 때 (목록을 다시 만들 때만)
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBodyListChanged);

/**
 * 
 */
UCLASS(BlueprintType)
class FACTORYTWIN_API UFactoryStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

	public:
		virtual void Initialize(FSubsystemCollectionBase& Collection) override;
		virtual void Deinitialize() override;

		// ---- Stations ----
		// 데이터 소스 불러오기 (묵 데이터)
		UFUNCTION(BlueprintCallable, Category = "Factory")
		void ApplyStationUpdate(const FStationState& Update);

		UFUNCTION(BlueprintCallable, Category = "Factory")
		void ReceiveHeartbeat(FName StationId);

		UFUNCTION(BlueprintCallable, Category = "Factory")
		bool GetStationState(FName StationId, FStationState& OutState) const;

		UPROPERTY(BlueprintAssignable, Category = "Factory")
		FOnStationChanged OnStationChanged;

		// ---- AGV ----
		UFUNCTION(BlueprintCallable, Category = "Factory|AGV")
		void ApplyAgvUpdate(const FAgvState& Update);

		UFUNCTION(BlueprintCallable, Category = "Factory|AGV")
		void ReceiveAgvHeartbeat(FName AgvId);

		UFUNCTION(BlueprintCallable, Category = "Factory|AGV")
		bool GetAgvState(FName AgvId, FAgvState& OutState) const;

		UPROPERTY(BlueprintAssignable, Category = "Factory|AGV")
		FOnAgvChanged OnAgvChanged;

		// 바뀐 대상의 ID만 알린다. 새 위젯(스트립·배지·상세)은 이것을 듣고 자기 ID인지 비교한다.
		// 기존 OnStationChanged·OnAgvChanged는 그대로 둔다 (목록 줄, 3D 액터가 계속 씀)
		UPROPERTY(BlueprintAssignable, Category = "Factory")
		FOnEntityIdChanged OnStationIdChanged;

		UPROPERTY(BlueprintAssignable, Category = "Factory|AGV")
		FOnEntityIdChanged OnAgvIdChanged;

		// ---- AGV 웹캠 위치 ----
		// 트윈 중계 프로그램(UDP)이 10Hz로 넣는다. ok:0이면 위치는 마지막 값 그대로 둔다
		UFUNCTION(BlueprintCallable, Category = "Factory|AGV")
		void ApplyAgvPose(const FAgvPose& Update);

		UFUNCTION(BlueprintCallable, Category = "Factory|AGV")
		bool GetAgvPose(FName AgvId, FAgvPose& OutPose) const;

		// 1초 넘게 ok:1이 없었으면 true ("위치 확인 안 됨")
		UFUNCTION(BlueprintPure, Category = "Factory|AGV")
		static bool IsPoseLost(const FAgvPose& Pose);

		UPROPERTY(BlueprintAssignable, Category = "Factory|AGV")
		FOnAgvPoseChanged OnAgvPoseChanged;

		// ---- 차체 (실습 08) ----
		// /state bodies 목록을 통째로 넣는다. 바뀐 차체만 OnBodyIdChanged, 목록이 바뀌면 OnBodyListChanged
		UFUNCTION(BlueprintCallable, Category = "Factory|Body")
		void SyncBodies(const TArray<FBodyState>& InBodies);

		UFUNCTION(BlueprintCallable, Category = "Factory|Body")
		bool GetBodyState(FName BodyId, FBodyState& OutState) const;

		// 서버가 보낸 순서 그대로 (보통 오래된 것 → 최근)
		UFUNCTION(BlueprintPure, Category = "Factory|Body")
		TArray<FBodyState> GetAllBodies() const;

		UPROPERTY(BlueprintAssignable, Category = "Factory|Body")
		FOnEntityIdChanged OnBodyIdChanged;

		UPROPERTY(BlueprintAssignable, Category = "Factory|Body")
		FOnBodyListChanged OnBodyListChanged;

		// "진행" / "멈춤" / "완료" / "보류" / "–" (모르는 글자는 그대로)
		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FText GetBodyStateLabel(const FString& State);

		UFUNCTION(BlueprintPure, Category = "Factory|View")
		TArray<FAgvState> GetAllAgvs() const;
		
		// 공정·AGV 통틀어 가장 최근에 받은 시각 (FPlatformTime 기준). 받은 적 없으면 0
		UFUNCTION(BlueprintPure, Category = "Factory|View")
		double GetLatestReceivedSeconds() const;

		// ---- Display helpers ----
		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FText GetOperationLabel(EOperationState Operation);

		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FText GetConnectionLabel(EDataFreshness Connection);

		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FText GetSourceLabel(EDataSource Source);

		// 화면(목록·스트립·배지·상세)에 쓰는 공정 상태색. st 기준
		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FLinearColor GetDisplayColor(const FStationState& State);

		// "G 초록" / "Yb 노랑 깜빡임" / "–"
		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FText GetLampLabel(ELampState Lamp);

		// 3D 램프에 칠할 색. lamp 기준. 깜빡이는 램프는 bBlinkOn=false일 때 꺼진 색
		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FLinearColor GetLampColor(const FStationState& State, bool bBlinkOn);

		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static bool IsLampBlinking(ELampState Lamp);

		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FText GetAgvModeLabel(EAgvMode Motion);

		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FText GetAgvMotionLabel(EAgvMotion Motion);

		UFUNCTION(BlueprintPure, Category = "Factory|Display")
		static FText GetPositionSourceLabel(EPositionSource Source);

		static constexpr double StaleAfterSeconds = 3.0;
		static constexpr double OfflineAfterSeconds = 10.0;
		static constexpr double PoseLostAfterSeconds = 1.0;

private:
	TMap<FName, FStationState> Stations;
	TMap<FName, FAgvState> Agvs;
	TMap<FName, FAgvPose> AgvPoses;
	TMap<FName, FBodyState> Bodies;  // 실습 08
	TArray<FName> BodyOrder;          // 실습 08: /state 순서

	FTSTicker::FDelegateHandle TickerHandle;

	bool CheckFreshness(float DeltaTime);

	// 화면에 보이는 값이 이전과 같은지 (같으면 저장만 하고 방송하지 않음)
	bool IsSameStationForView(const FStationState& Next) const;
	bool IsSameAgvForView(const FAgvState& Next) const;
	static EDataFreshness ConnectionForAge(double AgeSeconds);
};
