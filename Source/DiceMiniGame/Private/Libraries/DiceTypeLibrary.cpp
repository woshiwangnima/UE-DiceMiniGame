// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Libraries/DiceTypeLibrary.h"

#include "DiceMiniGame/Libraries/DicePaletteLibrary.h"

TArray<EDiceType> UDiceTypeLibrary::GetLegacyTypes()
{
	// D4 已从枚举移除；保留接口给旧蓝图调用（返回空）
	return {};
}

bool UDiceTypeLibrary::IsCanonicalType(const EDiceType Type)
{
	return DiceType::IsCanonical(Type);
}

int32 UDiceTypeLibrary::GetSides(const EDiceType Type)
{
	return DiceType::GetSides(Type);
}

int32 UDiceTypeLibrary::GetMaxFace(const EDiceType Type)
{
	return DiceType::GetMaxFace(Type);
}

bool UDiceTypeLibrary::IsValidType(const EDiceType Type)
{
	return DiceType::IsValid(Type);
}

TArray<EDiceType> UDiceTypeLibrary::GetAllTypes()
{
	return DiceType::GetCanonicalTypes();
}

FText UDiceTypeLibrary::GetTypeLabel(const EDiceType Type)
{
	switch (Type)
	{
	case EDiceType::D6:		return FText::FromString(TEXT("D6"));
	case EDiceType::D8:		return FText::FromString(TEXT("D8"));
	case EDiceType::D10:	return FText::FromString(TEXT("D10"));
	case EDiceType::D12:	return FText::FromString(TEXT("D12"));
	case EDiceType::D20:	return FText::FromString(TEXT("D20"));
	default:				return FText::FromString(TEXT("D?"));
	}
}

FText UDiceTypeLibrary::MakeDiceLabel(const EDiceType Type, const int32 Face)
{
	return FText::FromString(FString::Printf(TEXT("%s\u00B7%d"), *GetTypeLabel(Type).ToString(), Face));
}

FLinearColor UDiceTypeLibrary::GetColor(const EDiceType Type)
{
	// 统一走色阶：白 → 绿 → 蓝 → 紫 → 橙 → 红（D6 白 / D8 绿 / D10 蓝 / D12 紫 / D20 橙）
	return UDicePaletteLibrary::GetDiceColor(Type);
}
