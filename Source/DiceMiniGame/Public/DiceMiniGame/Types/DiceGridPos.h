// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceGridPos.generated.h"

/** 格位坐标（0 基）。对齐 GDD 16.2 的 FGridPos。 */
USTRUCT(BlueprintType)
struct FDiceGridPos
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 Column = 0;

	/** 0 = 第 1 行（靠近石板中心）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Board")
	int32 Row = 0;

	FDiceGridPos() = default;
	FDiceGridPos(const int32 InColumn, const int32 InRow) : Column(InColumn), Row(InRow) {}

	bool operator==(const FDiceGridPos& Other) const { return Column == Other.Column && Row == Other.Row; }
};
