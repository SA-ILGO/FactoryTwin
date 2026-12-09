// Fill out your copyright notice in the Description page of Project Settings.


#include "SelectionSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Engine/EngineTypes.h"
#include "HAL/IConsoleManager.h"
#include "Engine/HitResult.h"
#include "FactoryTypes.h"
#include "FactoryMap.h"
#include "StationActor.h"
#include "AgvActor.h"

void USelectionSubsystem::Deinitialize()
{
	Current = FSelectionTarget();
	Super::Deinitialize();
}

void USelectionSubsystem::Select(const FSelectionTarget& Target)
{
	// 종류나 ID 중 하나라도 비면 "선택 없음"으로 통일
	const FSelectionTarget Next = Target.IsSet() ? Target : FSelectionTarget();
	if (Next == Current)
	{
		return; // 같은 대상을 다시 눌러도 방송하지 않음
	}
	Current = Next;
	OnSelectionChanged.Broadcast(Current);
}

void USelectionSubsystem::SelectStation(FName StationId)
{
	Select(MakeSelectionTarget(ESelectionKind::Station, StationId));
}

void USelectionSubsystem::SelectAgv(FName AgvId)
{
	Select(MakeSelectionTarget(ESelectionKind::Agv, AgvId));
}

void USelectionSubsystem::SelectBody(FName BodyId)
{
	Select(MakeSelectionTarget(ESelectionKind::Body, BodyId));
}

void USelectionSubsystem::ClearSelection()
{
	Select(FSelectionTarget());
}

void USelectionSubsystem::SelectFromHit(const FHitResult& Hit)
{
	AActor* HitActor = Hit.bBlockingHit ? Hit.GetActor() : nullptr;

	if (const AStationActor* Station = Cast<AStationActor>(HitActor))
	{
		SelectStation(Station->StationId);
	}
	else if (const AAgvActor* Agv = Cast<AAgvActor>(HitActor))
	{
		SelectAgv(Agv->AgvId);
	}
	else if (const AFactoryMap* Map = Cast<AFactoryMap>(HitActor))
	{
		// 매트(구역)를 눌렀으면 가장 가까운 정지 지점
		const FName Stop = Map->FindNearestStop(Hit.ImpactPoint, StopPickRadiusCm * FactoryModel::MapToWorld);
		if (Stop.IsNone())
		{
			ClearSelection();
		}
		else
		{
			SelectStation(Stop);
		}
	}
	else
	{
		ClearSelection(); // 빈 곳
	}
}

bool USelectionSubsystem::IsSelected(ESelectionKind Kind, FName Id) const
{
	return Current.Kind == Kind && Current.Id == Id && Current.IsSet();
}

FSelectionTarget USelectionSubsystem::MakeSelectionTarget(ESelectionKind Kind, FName Id)
{
	FSelectionTarget Target;
	Target.Kind = Kind;
	Target.Id = Id;
	return Target;
}
// ---------------- 실습 08: 마우스 아래 고르기 ----------------

static TAutoConsoleVariable<int32> CVarTwinSelectLog(
	TEXT("twin.select.log"),
	0,
	TEXT("1 = 3D를 누를 때마다 맞힌 액터·컴포넌트를 Output Log에 적음 (엉뚱한 설비가 골라질 때 확인용)"));

bool USelectionSubsystem::SelectUnderCursor(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return false;
	}

	FHitResult Hit;
	// bTraceComplex = true: 블렌더에서 가져온 모델의 '자동 충돌 상자' 대신 실제 삼각형으로 잰다.
	// 자동 충돌은 ㄱ자 팔 전체를 큰 상자 하나로 덮어서, 옆 설비나 매트를 눌러도 이 설비가 맞는다
	PlayerController->GetHitResultUnderCursorByChannel(
		UEngineTypes::ConvertToTraceType(ECC_Visibility), /*bTraceComplex*/ true, Hit);

	if (CVarTwinSelectLog.GetValueOnGameThread() != 0)
	{
		UE_LOG(LogTemp, Display, TEXT("[TwinSelect] %s · 액터 %s · 컴포넌트 %s"),
			Hit.bBlockingHit ? TEXT("맞음") : TEXT("빈 곳"),
			Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("-"),
			Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("-"));
	}

	SelectFromHit(Hit);
	return Hit.bBlockingHit;
}
