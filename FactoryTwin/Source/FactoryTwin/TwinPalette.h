// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

// 실습 08: 화면 색을 한 곳에. UI 시안 '색 규칙'을 따른다.
//  - 빨강은 장비 이상(현장 이상 '발생', FAULT)에만
//  - 주황은 지연·끊김·경고(트윈 알림, 현장 이상 '봤다')
//  - 회색은 해제됨·모름
//  - 검사 NG는 빨강이 아니라 진한 외곽선 (품질 결과라서)
namespace TwinPalette
{
	inline FLinearColor Hex(const TCHAR* Text) { return FLinearColor::FromSRGBColor(FColor::FromHex(Text)); }

	// 글자
	inline FLinearColor Text()      { return Hex(TEXT("0F172A")); } // 기본 (거의 검정)
	inline FLinearColor TextSub()   { return Hex(TEXT("64748B")); } // 보조
	inline FLinearColor TextMuted() { return Hex(TEXT("94A3B8")); } // 해제됨 · 모름

	// 알림 줄: 왼쪽 띠 / 바탕
	inline FLinearColor ErrorBar()  { return Hex(TEXT("DC2626")); }
	inline FLinearColor ErrorBg()   { return Hex(TEXT("FEF2F2")); }
	inline FLinearColor WarnBar()   { return Hex(TEXT("F59E0B")); }
	inline FLinearColor WarnBg()    { return Hex(TEXT("FFF7E6")); }
	inline FLinearColor ClearBar()  { return Hex(TEXT("CBD5E1")); }
	inline FLinearColor RowBg()     { return Hex(TEXT("FFFFFF")); }

	// 선택 · 상태바
	inline FLinearColor Selected()  { return Hex(TEXT("E0E7F5")); }
	inline FLinearColor LinkOk()    { return Hex(TEXT("22C55E")); }
	inline FLinearColor LinkWarn()  { return Hex(TEXT("F59E0B")); }
	inline FLinearColor LinkIdle()  { return Hex(TEXT("94A3B8")); }
}
