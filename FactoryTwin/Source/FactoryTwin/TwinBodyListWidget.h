// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TwinPanelWidget.h"
#include "TwinBodyListWidget.generated.h"

class UPanelWidget;
class UTextBlock;
class UDataTable;
class UTwinBodyRowWidget;

// 실습 08: 왼쪽 목록 아래 "차체 · n" 묶음 (WBP_BodyList의 부모). WBP_EntityList 안의 "차체 · 다음 실습" 자리에 넣는다.
// 목록에 차체가 들어오거나 빠질 때만 줄을 다시 만들고, 값이 바뀌면 줄이 스스로 고친다
UCLASS(Abstract)
class FACTORYTWIN_API UTwinBodyListWidget : public UTwinPanelWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	TObjectPtr<UDataTable> StationDefs;

	// Class Defaults에서 WBP_BodyRow 지정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin")
	TSubclassOf<UTwinBodyRowWidget> RowClass;

	// 최근 몇 대까지 보일지 (위가 최근)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Twin", meta = (ClampMin = "1"))
	int32 MaxRows = 6;

	UFUNCTION(BlueprintCallable, Category = "Twin")
	void Rebuild();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TxtHeader;   // "차체 · 3"

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> BodyRows;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtEmpty;    // "차체 없음 (서버 모드에서 보임)"

private:
	UFUNCTION()
	void HandleBodyListChanged();
};
