// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceSetupConfigDataAsset.generated.h"

/**
 * 开局设置界面的配置（数据驱动）：骰型清单、默认骰袋、上限、文案。
 * 策划在 DA_DiceSetupConfig 里改，不用动 C++。
 */
UCLASS(BlueprintType, meta = (DisplayName = "Dice 开局设置配置"))
class DICEMINIGAME_API UDiceSetupConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UDiceSetupConfigDataAsset();

	/** 界面可配置的骰型（顺序 = 页签顺序）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice Types")
	TArray<EDiceType> DiceTypes;

	/** 玩家默认骰袋（重置默认时用）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defaults")
	FDiceBagConfig DefaultPlayerBag;

	/** 对手默认骰袋。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defaults")
	FDiceBagConfig DefaultOpponentBag;

	/** 单个骰型的携带数量上限。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Limits", meta = (ClampMin = "1"))
	int32 MaxDiceCountPerType = 12;

	/** 单面权重上限（0 = 该面不出现）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Limits", meta = (ClampMin = "1"))
	int32 MaxFaceWeight = 9;

	/** 竖屏断点：可用宽度低于该值（或高 > 宽）时上下堆叠。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "320"))
	float PortraitWidthThreshold = 900.f;

	/** 逐面权重列表的可视高度。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "120"))
	float FaceScrollHeight = 300.f;

	/** 面板宽度（横屏）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	float LeftPanelWidth = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	float RightPanelWidth = 470.f;

	// ---- 文案 ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText TitleText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText PlayerTabText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText OpponentTabText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText StartButtonText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText CountHeaderText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText DrawHeaderText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText FaceHeaderText;

	/** 默认数据资产路径（留空时用这个）。 */
	static const TCHAR* GetDefaultAssetPath()
	{
		return TEXT("/Game/Data/DA_DiceSetupConfig.DA_DiceSetupConfig");
	}
};
