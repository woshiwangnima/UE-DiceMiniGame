// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceEase.h"
#include "Styling/SlateBrush.h"

class UBorder;
class UDiceUIAnimator;
class UDiceUIThemeSettings;
class UImage;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UTextBlock;
class UWidget;
class UWidgetTree;

/**
 * HUD 的「美术工具箱」（私有实现细节，不对外）。
 *
 * 三条原则：
 *   1. 材质优先、纯色兜底：材质缺失时用 FSlateBrush 圆角笔刷，画面不至于崩；
 *   2. 所有动态材质都缓存在控件上（MaterialInstanceDynamic），不允许每帧 NewObject；
 *   3. 动效统一走 UDiceUIAnimator，并在主题里给了总开关和速度倍率。
 */
namespace DiceUI
{
	DICEMINIGAME_API const UDiceUIThemeSettings& Theme();

	/** 动效时长（按主题速度缩放；关掉动效时返回 0 → 补间会立刻跳到终态）。 */
	DICEMINIGAME_API float Duration(float Seconds);

	/** WidgetTree 算不算「空」：没有根，或者根是个一个子控件都没有的面板（空 WBP 常见的空 CanvasPanel）。 */
	DICEMINIGAME_API bool IsTreeEmpty(const UWidgetTree* Tree);

	DICEMINIGAME_API FSlateFontInfo MakeFont(int32 Size, bool bBold = false);

	/** 圆角实心笔刷（材质缺失时的兜底外观）。 */
	DICEMINIGAME_API FSlateBrush MakeRoundedBrush(const FLinearColor& Color, float CornerRadius = 0.f, float OutlineWidth = 0.f, const FLinearColor& OutlineColor = FLinearColor::Transparent);

	DICEMINIGAME_API UTextBlock* MakeText(UWidgetTree* Tree, FName Name, const FText& InText, int32 Size, const FLinearColor& Color, bool bBold = false, bool bShadow = true);

	/** 给已有 TextBlock 套上主题字体/配色/投影。 */
	DICEMINIGAME_API void StyleText(UTextBlock* Text, int32 Size, const FLinearColor& Color, bool bBold = false, bool bShadow = true);

	/** 圆角底板（Border）。 */
	DICEMINIGAME_API UBorder* MakePanel(UWidgetTree* Tree, FName Name, const FLinearColor& Color, float CornerRadius = 8.f, float OutlineWidth = 0.f, const FLinearColor& OutlineColor = FLinearColor::Transparent);

	/** 套材质的 Border（材质优先，缺了退化成圆角纯色）。 */
	DICEMINIGAME_API UBorder* MakeMaterialPanel(UWidgetTree* Tree, FName Name, const TSoftObjectPtr<UMaterialInterface>& Material, TObjectPtr<UMaterialInstanceDynamic>& OutMID, const FLinearColor& FallbackColor, float CornerRadius = 8.f, const FLinearColor& Tint = FLinearColor::White);

	/** 套材质的 Image（材质优先，缺了退化成纯色）。 */
	DICEMINIGAME_API UImage* MakeMaterialImage(UWidgetTree* Tree, FName Name, const TSoftObjectPtr<UMaterialInterface>& Material, TObjectPtr<UMaterialInstanceDynamic>& OutMID, const FLinearColor& FallbackColor, const FLinearColor& Tint = FLinearColor::White);

	/** 既有的 UImage 换成材质笔刷（找不到材质就返回 nullptr）。 */
	DICEMINIGAME_API UMaterialInstanceDynamic* ApplyMaterial(UWidget* Owner, UImage* Image, const TSoftObjectPtr<UMaterialInterface>& Material);

	/** 既有的 UBorder 换成材质笔刷（找不到材质就返回 nullptr）。 */
	DICEMINIGAME_API UMaterialInstanceDynamic* ApplyMaterialToBorder(UWidget* Owner, UBorder* Panel, const TSoftObjectPtr<UMaterialInterface>& Material);

	/** 统一的「播一段」：动效关闭或时长 0 时直接跳终态。 */
	DICEMINIGAME_API int32 Play(UDiceUIAnimator* Animator, float Seconds, EDiceEase Ease, TFunction<void(float)> Update, TFunction<void()> Finish = nullptr, float Delay = 0.f);

	DICEMINIGAME_API int32 PlayLoop(UDiceUIAnimator* Animator, float Period, TFunction<void(float)> Update);
}
