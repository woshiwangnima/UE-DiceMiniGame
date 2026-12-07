// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceType.generated.h"

/**
 * 骰型（对齐 GDD 4.2 / 5.1）。
 *
 * 只保留「停稳后一定贴面、且对面朝上」的中心对称多面体（D6/D8/D10/D12/D20）：
 * 这样「上方面点数」永远等于上报点数。正四面体（原 D4）不满足该性质，已移除。
 */
UENUM(BlueprintType)
enum class EDiceType : uint8
{
	D6	UMETA(DisplayName = "D6"),
	D8	UMETA(DisplayName = "D8"),
	D10	UMETA(DisplayName = "D10"),
	D12	UMETA(DisplayName = "D12"),
	D20	UMETA(DisplayName = "D20")
};

/**
 * EDiceType 的静态信息。
 *
 * UENUM 不允许带成员函数，按 UE 惯例把「枚举自己的方法」放在同头文件的 constexpr 自由函数里：
 * 无反射、无链接依赖，C++ 侧直接用；蓝图侧由 UDiceTypeLibrary 包装同样的语义。
 */
namespace DiceType
{
	/** 面数：D6 = 6 … D20 = 20。 */
	constexpr int32 GetSides(const EDiceType Type)
	{
		switch (Type)
		{
		case EDiceType::D6:		return 6;
		case EDiceType::D8:		return 8;
		case EDiceType::D10:	return 10;
		case EDiceType::D12:	return 12;
		case EDiceType::D20:	return 20;
		}
		return 0;
	}

	/** 该骰型的点数范围是 [1, GetSides()]。 */
	constexpr int32 GetMaxFace(const EDiceType Type)
	{
		return GetSides(Type);
	}

	/** 是否是已知骰型（防止脏数据）。 */
	constexpr bool IsValid(const EDiceType Type)
	{
		return GetSides(Type) > 0;
	}

	/** 枚举里的骰型总数。 */
	constexpr int32 Num()
	{
		return 5;
	}

	/** 全部骰型都是「停稳后必有一面朝上」的规范骰（保留接口，语义恒为 true）。 */
	constexpr bool IsCanonical(const EDiceType Type)
	{
		return IsValid(Type);
	}

	/** 骰型列表（低面数 → 高面数）。 */
	inline TArray<EDiceType> GetCanonicalTypes()
	{
		return { EDiceType::D6, EDiceType::D8, EDiceType::D10, EDiceType::D12, EDiceType::D20 };
	}
}
