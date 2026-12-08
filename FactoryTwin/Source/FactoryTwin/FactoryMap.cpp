// Fill out your copyright notice in the Description page of Project Settings.


#include "FactoryMap.h"
#include "Components/SceneComponent.h"
#include "Components/SplineComponent.h"
#include "FactoryTypes.h"

namespace
{
	constexpr float CornerRadius = 14.0f; // 경로 모서리 반지름 (cm)
	constexpr float PathHeight = 0.8f;    // 경로 높이: 매트 윗면(Z = 0) 바로 위
}

AFactoryMap::AFactoryMap()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 블렌더 맵 모델의 원점은 매트 중앙이고, 1 BU = 100cm로 들어와 있다.
	// 이 컴포넌트 하나로 위치와 크기를 맞추고, 모델 메시는 블루프린트에서 (0, 0, 0)에 붙인다.
	ModelRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ModelRoot"));
	ModelRoot->SetupAttachment(SceneRoot);
	ModelRoot->SetRelativeLocation(FactoryModel::Origin());
	ModelRoot->SetRelativeScale3D(FVector(FactoryModel::Scale));

	LoopSpline = CreateDefaultSubobject<USplineComponent>(TEXT("LoopSpline"));
	LoopSpline->SetupAttachment(SceneRoot);
}

void AFactoryMap::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildPath(); // 에디터 미리보기: 배치하거나 값을 바꿀 때마다 다시 만듦
}

void AFactoryMap::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	BuildPath(); // 모든 BeginPlay보다 먼저 실행되므로, 다른 액터가 정지 지점 거리를 물어볼 수 있음
}

void AFactoryMap::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogTemp, Log, TEXT("FactoryMap: loop length %.1f cm, %d stops"), GetLoopLength(), StopPointIndex.Num());
}

void AFactoryMap::BuildPath()
{
	LoopSpline->ClearSplinePoints(false);
	StopPointIndex.Reset();

	// 경로 점 하나 추가. 좌표는 배치도 기준(cm)으로 적고, 넣을 때 언리얼 크기로 키움
	auto AddPoint = [this](float X, float Y, FName Stop)
		{
			const float K = FactoryModel::MapToWorld;
			LoopSpline->AddSplinePoint(FVector(X * K, Y * K, PathHeight), ESplineCoordinateSpace::Local, false);
			const int32 Index = LoopSpline->GetNumberOfSplinePoints() - 1;
			LoopSpline->SetSplinePointType(Index, ESplinePointType::Linear, false);

			if (!Stop.IsNone())
			{
				StopPointIndex.Add(Stop, Index);
			}
		};

	// 4분의 1 원을 직선 6조각으로 근사 (시작점은 이미 경로에 있음)
	auto AddArc = [&AddPoint](float CX, float CY, float FromDeg, float ToDeg)
		{
			constexpr int32 Steps = 6;
			for (int32 i = 1; i <= Steps; ++i)
			{
				const float Rad = FMath::DegreesToRadians(FMath::Lerp(FromDeg, ToDeg, i / static_cast<float>(Steps)));
				AddPoint(CX + CornerRadius * FMath::Cos(Rad), CY + CornerRadius * FMath::Sin(Rad), NAME_None);
			}
		};

	// 반시계 방향 한 바퀴: LOAD 정지 지점에서 출발해 북쪽(-Y)으로
	AddPoint(50.0f, 15.0f, TEXT("LOAD"));
	AddPoint(29.0f, 15.0f, NAME_None);
	AddArc(29.0f, 29.0f, -90.0f, -180.0f);
	AddPoint(15.0f, 38.87f, TEXT("P1"));
	AddPoint(15.0f, 67.5f, TEXT("P2"));
	AddPoint(15.0f, 71.0f, NAME_None);
	AddArc(29.0f, 71.0f, 180.0f, 90.0f);
	AddPoint(38.87f, 85.0f, TEXT("P3"));
	AddPoint(67.5f, 85.0f, TEXT("P4"));
	AddPoint(71.0f, 85.0f, NAME_None);
	AddArc(71.0f, 71.0f, 90.0f, 0.0f);
	AddPoint(85.0f, 43.63f, TEXT("INSP"));
	AddPoint(85.0f, 29.0f, NAME_None);
	AddArc(71.0f, 29.0f, 0.0f, -90.0f);

	// 닫힌 고리: (71, 15) → LOAD
	LoopSpline->SetClosedLoop(true, false);
	LoopSpline->UpdateSpline();
}

float AFactoryMap::GetLoopLength() const
{
	return LoopSpline ? LoopSpline->GetSplineLength() : 0.0f;
}

bool AFactoryMap::HasStop(FName StationId) const
{
	return StopPointIndex.Contains(StationId);
}

float AFactoryMap::GetStopDistance(FName StationId) const
{
	// 정지 지점의 Spline 점 번호 → LOAD(0)부터의 경로 거리
	if (const int32* Index = StopPointIndex.Find(StationId))
	{
		return LoopSpline->GetDistanceAlongSplineAtSplinePoint(*Index);
	}

	UE_LOG(LogTemp, Warning, TEXT("FactoryMap: unknown stop %s"), *StationId.ToString());
	return 0.0f;
}

float AFactoryMap::ForwardDistance(float FromDistance, float ToDistance) const
{
	const float Length = GetLoopLength();
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return 0.0f;
	}

	// 진행 방향으로만 잰 거리 (한 바퀴 경계를 넘어도 음수가 되지 않게)
	float D = FMath::Fmod(ToDistance - FromDistance, Length);
	if (D < 0.0f)
	{
		D += Length;
	}

	// "거의 한 바퀴"는 이미 도착한 것으로 처리 (부동소수점 오차)
	return (D > Length - 0.05f) ? 0.0f : D;
}

float AFactoryMap::WrapDistance(float Distance) const
{
	const float Length = GetLoopLength();
	if (Length <= KINDA_SMALL_NUMBER)
	{
		return 0.0f;
	}

	float D = FMath::Fmod(Distance, Length);
	return (D < 0.0f) ? D + Length : D;
}

FVector AFactoryMap::GetLocationAtDistance(float Distance) const
{
	// World 기준이라 맵 액터를 옮겨도 AGV가 함께 맞춰짐
	return LoopSpline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
}

FRotator AFactoryMap::GetRotationAtDistance(float Distance) const
{
	return LoopSpline->GetRotationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
}

FVector AFactoryMap::GetStopLocation(FName StationId) const
{
	if (const int32* Index = StopPointIndex.Find(StationId))
	{
		return LoopSpline->GetLocationAtSplinePoint(*Index, ESplineCoordinateSpace::World);
	}
	return FVector::ZeroVector;
}

FVector AFactoryMap::LayoutToWorld(FVector2D LayoutCm) const
{
	// BuildPath의 AddPoint와 같은 계산 (배치도 cm × MapToWorld, 경로 높이) 뒤에 액터 위치·회전을 입힘
	const float K = FactoryModel::MapToWorld;
	const FVector Local(LayoutCm.X * K, LayoutCm.Y * K, PathHeight);
	return GetActorTransform().TransformPosition(Local);
}

FVector2D AFactoryMap::WorldToLayout(FVector WorldLocation) const
{
	const float K = FactoryModel::MapToWorld;
	const FVector Local = GetActorTransform().InverseTransformPosition(WorldLocation);
	return FVector2D(Local.X / K, Local.Y / K);
}

float AFactoryMap::LayoutYawToWorldYaw(float LayoutYawDeg) const
{
	return GetActorRotation().Yaw + LayoutYawDeg;
}

FName AFactoryMap::FindNearestStop(FVector WorldLocation, float MaxDistance) const
{
	FName Best = NAME_None;
	float BestDistance = MaxDistance;
	for (const TPair<FName, int32>& Pair : StopPointIndex)
	{
		const FVector StopLocation = LoopSpline->GetLocationAtSplinePoint(Pair.Value, ESplineCoordinateSpace::World);
		
		// 높이는 무시하고 바닥 평면에서만 잼
		const float Distance = FVector::Dist2D(StopLocation, WorldLocation);
		if (Distance <= BestDistance)
		{
			BestDistance = Distance;
			Best = Pair.Key;
		}
	}
	return Best;
}