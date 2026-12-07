// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceEase.generated.h"

/**
 * UI 补间缓动曲线。
 *
 * UENUM 不允许带成员函数，求值函数按惯例放同头文件的 free function（namespace DiceEase）。
 */
UENUM(BlueprintType)
enum class EDiceEase : uint8
{
	Linear		UMETA(DisplayName = "线性"),
	OutCubic	UMETA(DisplayName = "缓出（立方）"),
	InCubic		UMETA(DisplayName = "缓入（立方）"),
	InOutSine	UMETA(DisplayName = "正弦进出"),
	OutBack		UMETA(DisplayName = "回弹（过冲）"),
	OutElastic	UMETA(DisplayName = "弹性")
};

namespace DiceEase
{
	/** 输入输出都是 0–1。 */
	inline float Evaluate(const EDiceEase Ease, const float Alpha)
	{
		const float A = FMath::Clamp(Alpha, 0.f, 1.f);

		switch (Ease)
		{
		case EDiceEase::OutCubic:
		{
			const float Inv = 1.f - A;
			return 1.f - Inv * Inv * Inv;
		}
		case EDiceEase::InCubic:
			return A * A * A;

		case EDiceEase::InOutSine:
			return -(FMath::Cos(PI * A) - 1.f) * 0.5f;

		case EDiceEase::OutBack:
		{
			constexpr float C1 = 1.70158f;
			constexpr float C3 = C1 + 1.f;
			const float X = A - 1.f;
			return 1.f + C3 * X * X * X + C1 * X * X;
		}
		case EDiceEase::OutElastic:
		{
			if (A <= 0.f)
			{
				return 0.f;
			}
			if (A >= 1.f)
			{
				return 1.f;
			}
			constexpr float C4 = (2.f * PI) / 3.f;
			return FMath::Pow(2.f, -10.f * A) * FMath::Sin((A * 10.f - 0.75f) * C4) + 1.f;
		}
		case EDiceEase::Linear:
		default:
			return A;
		}
	}
}
