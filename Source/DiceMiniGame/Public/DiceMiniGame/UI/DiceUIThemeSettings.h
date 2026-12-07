// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DiceUIThemeSettings.generated.h"

class UMaterialInterface;

/**
 * 对战 HUD 的美术参数（Project Settings → Game → Dice UI 主题）。
 *
 * 设计意图：
 *   - 颜色 / 字号 / 格子尺寸全部集中在这里，策划改数值不用碰 C++；
 *   - 材质是 TSoftObjectPtr，灰度工程里材质缺了也不会崩，C++ 会退化成纯色圆角笔刷；
 *   - 参数全部 config，可以直接写 DefaultGame.ini 做多套皮肤。
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Dice UI 主题"))
class DICEMINIGAME_API UDiceUIThemeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDiceUIThemeSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// ---- 调色板 -------------------------------------------------------------

	/** 背景中心（近乎全黑，偏冷紫）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor InkBlack = FLinearColor(0.032f, 0.028f, 0.040f, 1.0f);

	/** 血墨（画面边缘的红色有机边框）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor InkRed = FLinearColor(0.420f, 0.045f, 0.055f, 1.0f);

	/** 石板亮面。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor StoneWarm = FLinearColor(0.470f, 0.415f, 0.355f, 1.0f);

	/** 石板暗面 / 空格。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor StoneShadow = FLinearColor(0.135f, 0.115f, 0.115f, 1.0f);

	/** 骰骨白。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor Bone = FLinearColor(0.930f, 0.900f, 0.820f, 1.0f);

	/** 强调金（当前行动方 / 免疫）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor Gold = FLinearColor(0.950f, 0.780f, 0.360f, 1.0f);

	/** 主文字（骨白）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor TextBright = FLinearColor(0.960f, 0.940f, 0.880f, 1.0f);

	/** 次要文字（做旧灰）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor TextDim = FLinearColor(0.620f, 0.585f, 0.520f, 1.0f);

	/** 骨面/石板上的墨色文字。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor TextInk = FLinearColor(0.100f, 0.085f, 0.080f, 1.0f);

	/** 会被摧毁（危险）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor Danger = FLinearColor(0.850f, 0.180f, 0.160f, 1.0f);

	/** 合法落点（安全）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "调色板")
	FLinearColor Safe = FLinearColor(0.550f, 0.800f, 0.450f, 1.0f);

	// ---- 布局 ---------------------------------------------------------------

	/** 骰子格边长（1080p 设计尺寸）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "32.0"))
	float CellSize = 104.f;

	/** 同列上下两格的间距。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "0.0"))
	float CellGap = 8.f;

	/** 列与列之间的间距。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "0.0"))
	float ColumnSpacing = 46.f;

	/** 骰面数字字号。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "8"))
	int32 FaceFontSize = 42;

	/** 骰型角标（D8）字号。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "6"))
	int32 TypeFontSize = 13;

	/** 列分字号。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "8"))
	int32 ColumnScoreFontSize = 30;

	/** 角色名字号。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "8"))
	int32 NameFontSize = 26;

	/** 总分数号。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "8"))
	int32 TotalScoreFontSize = 54;

	/** 回合 / 阶段字号。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "6"))
	int32 HeaderFontSize = 20;

	/** 日志字号。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "布局", meta = (ClampMin = "6"))
	int32 LogFontSize = 15;

	// ---- 动效 ---------------------------------------------------------------

	/** 总开关：关掉后所有补间直接跳到终态（给低配/晕动敏感用）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "动效")
	bool bEnableAnimations = true;

	/** 动效播放速度倍率。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "动效", meta = (ClampMin = "0.1"))
	float AnimSpeed = 1.0f;

	/** 落骰砸下时长（秒）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "动效", meta = (ClampMin = "0.02"))
	float DieSlamDuration = 0.24f;

	/** 预览呼吸周期（秒）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "动效", meta = (ClampMin = "0.2"))
	float PreviewPulsePeriod = 1.10f;

	/** 机位窗开演时长（秒）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "动效", meta = (ClampMin = "0.05"))
	float PaneRevealDuration = 0.42f;

	// ---- 材质（UI 域，可选） -------------------------------------------------

	/** 全屏背景：血墨边框 + 中心压暗。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "材质")
	TSoftObjectPtr<UMaterialInterface> InkFieldMaterial;

	/** 中央石板：噪点石纹 + 裂纹 + 圆角。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "材质")
	TSoftObjectPtr<UMaterialInterface> SlabMaterial;

	/** 骰子格：圆角骨面 + 墨边 + 高光描边。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "材质")
	TSoftObjectPtr<UMaterialInterface> DieTileMaterial;

	/** 机位窗：圆角 + 暗角 + 扫描线 + 玻璃调色。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "材质")
	TSoftObjectPtr<UMaterialInterface> PaneMaterial;

	/** 角色位纹章（没有立绘时的占位）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "材质")
	TSoftObjectPtr<UMaterialInterface> RuneMaterial;

	/** 面板底（圆角 + 轻微颗粒）。 */
	UPROPERTY(config, EditAnywhere, BlueprintReadOnly, Category = "材质")
	TSoftObjectPtr<UMaterialInterface> PanelMaterial;

	static const UDiceUIThemeSettings& Get() { return *GetDefault<UDiceUIThemeSettings>(); }
};
