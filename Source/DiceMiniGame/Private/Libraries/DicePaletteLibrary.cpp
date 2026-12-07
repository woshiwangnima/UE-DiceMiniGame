// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Libraries/DicePaletteLibrary.h"

namespace DicePalettePrivate
{
	/** 白 → 绿 → 蓝 → 紫 → 橙 → 红 */
	static const FLinearColor TierColors[] = {
		FLinearColor(0.920f, 0.915f, 0.890f, 1.f),	// 0 白
		FLinearColor(0.290f, 0.720f, 0.360f, 1.f),	// 1 绿
		FLinearColor(0.265f, 0.545f, 0.900f, 1.f),	// 2 蓝
		FLinearColor(0.600f, 0.350f, 0.850f, 1.f),	// 3 紫
		FLinearColor(0.950f, 0.600f, 0.200f, 1.f),	// 4 橙
		FLinearColor(0.850f, 0.215f, 0.195f, 1.f)	// 5 红
	};

	static const TCHAR* TierNames[] = {
		TEXT("白"), TEXT("绿"), TEXT("蓝"), TEXT("紫"), TEXT("橙"), TEXT("红")
	};
}

int32 UDicePaletteLibrary::GetTierCount()
{
	return UE_ARRAY_COUNT(DicePalettePrivate::TierColors);
}

FLinearColor UDicePaletteLibrary::GetTierColor(const int32 Tier)
{
	const int32 Count = GetTierCount();
	const int32 Index = FMath::Clamp(Tier, 0, Count - 1);
	return DicePalettePrivate::TierColors[Index];
}

FText UDicePaletteLibrary::GetTierName(const int32 Tier)
{
	const int32 Count = GetTierCount();
	const int32 Index = FMath::Clamp(Tier, 0, Count - 1);
	return FText::FromString(DicePalettePrivate::TierNames[Index]);
}

TArray<FLinearColor> UDicePaletteLibrary::GetAllTierColors()
{
	TArray<FLinearColor> Colors;
	Colors.Reserve(GetTierCount());
	for (int32 Index = 0; Index < GetTierCount(); ++Index)
	{
		Colors.Add(DicePalettePrivate::TierColors[Index]);
	}
	return Colors;
}

int32 UDicePaletteLibrary::GetDiceTier(const EDiceType Type)
{
	switch (Type)
	{
	case EDiceType::D6:		return 0;	// 白
	case EDiceType::D8:		return 1;	// 绿
	case EDiceType::D10:	return 2;	// 蓝
	case EDiceType::D12:	return 3;	// 紫
	case EDiceType::D20:	return 4;	// 橙
	default:				return 0;
	}
}

FLinearColor UDicePaletteLibrary::GetDiceColor(const EDiceType Type)
{
	return GetTierColor(GetDiceTier(Type));
}

FLinearColor UDicePaletteLibrary::GetReadableTextColor(const FLinearColor Background)
{
	// Rec.601 亮度：亮底用墨色，暗底用骨白（GDD 12.4 文字与颜色解耦）
	const float Luma = 0.299f * Background.R + 0.587f * Background.G + 0.114f * Background.B;
	return Luma > 0.55f
		? FLinearColor(0.100f, 0.085f, 0.080f, 1.f)
		: FLinearColor(0.960f, 0.940f, 0.880f, 1.f);
}
