// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceTypeLibrary.generated.h"

/**
 * 骰型的蓝图访问层。
 * C++ 侧请直接用 Enums/DiceType.h 里的 constexpr 函数（零开销），这里只负责暴露给蓝图/UI。
 */
UCLASS()
class DICEMINIGAME_API UDiceTypeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 面数：D4 = 4 … D10 = 10。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static int32 GetSides(EDiceType Type);

	/** 该骰型的点数范围是 [1, GetSides()]。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static int32 GetMaxFace(EDiceType Type);

	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static bool IsValidType(EDiceType Type);

	/** 规范骰（D6/D8/D10/D12/D20）：停稳后必有一面朝上，读数与物理一致。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static TArray<EDiceType> GetAllTypes();

	/** legacy 骰型（D4：面朝上 = 顶点着地，读数不稳定，仅教学/娱乐用）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static TArray<EDiceType> GetLegacyTypes();

	/** 该骰型是否属于「停稳后必有一面朝上」的规范集合。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static bool IsCanonicalType(EDiceType Type);

	/** "D8"。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static FText GetTypeLabel(EDiceType Type);

	/** "D8·7"（骰型 + 点数，不依赖颜色辨识，GDD 12.4）。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static FText MakeDiceLabel(EDiceType Type, int32 Face);

	/** 可访问性配色（GDD 12.4）：D4 白 / D6 金 / D8 蓝 / D10 红。 */
	UFUNCTION(BlueprintPure, Category = "Dice|Type")
	static FLinearColor GetColor(EDiceType Type);
};
