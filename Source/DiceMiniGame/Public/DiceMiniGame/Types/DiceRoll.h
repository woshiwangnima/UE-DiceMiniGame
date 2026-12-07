// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceRoll.generated.h"

/**
 * 一枚骰子的落地结果。对齐 GDD 16.3 FRollRecord。
 * 纯数据：不提供骰型元数据方法，面数等请用 DiceType::GetSides() / UDiceTypeLibrary。
 */
USTRUCT(BlueprintType)
struct FDiceRoll
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	EDiceType Type = EDiceType::D6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	int32 Face = 1;

	/** 骰袋归属（0 / 1）。骰池中的中立骰子沿用其出袋归属。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	int32 OwnerIndex = 0;

	/** 本局唯一序号，用于 UI 选中追踪。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	int32 DieId = 0;

	/** 底部免疫（被免疫的骰子右下角显示「免」）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	bool bBottomImmune = false;

	UPROPERTY(BlueprintReadOnly, Category = "Board")
	int32 BoardRow = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category = "Board")
	bool bImmovable = false;
	UPROPERTY(BlueprintReadOnly, Category = "Board")
	bool bIndestructible = false;

	FDiceRoll() = default;

	FDiceRoll(const EDiceType InType, const int32 InFace, const int32 InOwner = 0, const int32 InDieId = 0)
		: Type(InType)
		, Face(InFace)
		, OwnerIndex(InOwner)
		, DieId(InDieId)
	{
	}

	/** 点数是否落在该骰型的合法范围内。 */
	bool IsFaceValid() const
	{
		return DiceType::IsValid(Type) && Face >= 1 && Face <= DiceType::GetMaxFace(Type);
	}
};
