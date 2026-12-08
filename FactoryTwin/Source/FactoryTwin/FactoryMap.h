// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactoryMap.generated.h"

class USceneComponent;
class USplineComponent;

UCLASS()
class FACTORYTWIN_API AFactoryMap : public AActor
{
	GENERATED_BODY()

public:
	AFactoryMap();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;

	// 한 바퀴 길이 (cm)
	UFUNCTION(BlueprintPure, Category = "Map")
	float GetLoopLength() const;

	// 이 이름의 정지 지점이 경로에 있는지
	UFUNCTION(BlueprintPure, Category = "Map")
	bool HasStop(FName StationId) const;

	// LOAD 정지 지점(0)부터 해당 정지 지점까지의 경로 거리
	UFUNCTION(BlueprintPure, Category = "Map")
	float GetStopDistance(FName StationId) const;

	// 한 지점에서 다른 지점까지 진행 방향(반시계)으로 잰 거리
	UFUNCTION(BlueprintPure, Category = "Map")
	float ForwardDistance(float FromDistance, float ToDistance) const;

	// 거리를 0 ~ 한 바퀴 길이 범위로 되돌림
	UFUNCTION(BlueprintPure, Category = "Map")
	float WrapDistance(float Distance) const;

	// 경로 거리 → 월드 좌표
	UFUNCTION(BlueprintPure, Category = "Map")
	FVector GetLocationAtDistance(float Distance) const;

	// 경로 거리 → 그 지점의 진행 방향
	UFUNCTION(BlueprintPure, Category = "Map")
	FRotator GetRotationAtDistance(float Distance) const;

	// 정지 지점의 월드 좌표 (없으면 ZeroVector)
	UFUNCTION(BlueprintPure, Category = "Map")
	FVector GetStopLocation(FName StationId) const;

	// 월드 좌표에서 가장 가까운 정지 지점. MaxDistance 밖이면 None
	UFUNCTION(BlueprintPure, Category = "Map")
	FName FindNearestStop(FVector WorldLocation, float MaxDistance) const;

	// 실습 07: 배치도 좌표(cm, BuildPath의 AddPoint와 같은 좌표) → 월드 좌표 (경로 높이).
	// 웹캠 위치를 3D에 놓을 때 씀. 맵 액터를 옮기거나 돌려도 함께 맞춰짐
	UFUNCTION(BlueprintPure, Category = "Map")
	FVector LayoutToWorld(FVector2D LayoutCm) const;

	// 실습 07: 월드 좌표 → 배치도 좌표(cm). twin.bridge.stops 가 정지 지점의 mm를 계산할 때 씀
	UFUNCTION(BlueprintPure, Category = "Map")
	FVector2D WorldToLayout(FVector WorldLocation) const;

	// 실습 07: 배치도 위의 방향(도) → 월드 yaw (맵 액터의 회전을 더함)
	UFUNCTION(BlueprintPure, Category = "Map")
	float LayoutYawToWorldYaw(float LayoutYawDeg) const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<USceneComponent> SceneRoot;

	// 위치 = 매트 중앙 (71, 69.5, 0), 크기 = 0.2553배
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<USceneComponent> ModelRoot;

	// AGV가 따라가는 경로 (에디터에서만 보이는 계산용 선)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<USplineComponent> LoopSpline;

private:
	// 정지 지점 이름 → Spline 점 번호 (경로를 만들 때마다 다시 채움)
	TMap<FName, int32> StopPointIndex;

	void BuildPath();
};
