// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Types/DiceBagState.h"
#include "DiceCharacterPlateWidget.generated.h"

class UBorder;
class UDiceUIAnimator;
class UHorizontalBox;
class UImage;
class UMaterialInstanceDynamic;
class UTextBlock;

/**
 * 角色牌（HUD 左右两侧）：立绘位 + 名字 + 总分。
 *
 * 参考图里「圣羊 29」/「拉陶鼠 26」就是这种结构。
 * 目前没有立绘资源，用 M_UI_Rune 的程序化纹章占位；后续把 RuneImage 换成
 * 角色渲染（SceneCapture）或 2D 立绘即可，C++ 接口不变。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 角色牌"))
class DICEMINIGAME_API UDiceCharacterPlateWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plate")
	int32 PlayerIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plate")
	FText CharacterName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plate")
	bool bIsOpponent = false;

	UPROPERTY(BlueprintReadOnly, Category = "Plate")
	int32 Score = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Plate")
	bool bIsActive = false;

	/** 纹章尺寸（像素）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plate", meta = (ClampMin = "32.0"))
	float RuneSize = 112.f;

	/** 骰袋里骰子图标的尺寸。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plate", meta = (ClampMin = "16.0"))
	float BagDieSize = 34.f;

	/** 骰袋（分数下方横向列表：骰子 + 数量）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Plate")
	FDiceBagState Bag;

	UFUNCTION(BlueprintCallable, Category = "Plate")
	void SetCharacterName(const FText& InName);

	/** 刷新骰袋列表（按枚举定义的骰型顺序，数量为 0 的不显示）。 */
	UFUNCTION(BlueprintCallable, Category = "Plate")
	void SetBag(const FDiceBagState& InBag);

	/** 分数变化时做数字滚动 + 弹一下。 */
	UFUNCTION(BlueprintCallable, Category = "Plate")
	void SetScore(int32 InScore, bool bAnimate = true);

	/** 当前行动方高亮。 */
	UFUNCTION(BlueprintCallable, Category = "Plate")
	void SetActive(bool bInActive);

	UFUNCTION(BlueprintPure, Category = "Plate")
	FText GetCharacterName() const { return CharacterName; }

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Plate")
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Plate")
	TObjectPtr<UTextBlock> ScoreText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Plate")
	TObjectPtr<UImage> RuneImage;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Plate")
	TObjectPtr<UBorder> FrameBorder;

	/** 分数下方那一行骰袋。 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Plate")
	TObjectPtr<UHorizontalBox> BagRow;

	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<UDiceUIAnimator> Animator;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RuneMID;

	public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FPortraitAction, int32);
	FPortraitAction OnPortraitAction;
	FText SkillDescription;
	void SetRedrawCount(int32 Count, bool bCanUse);
private:
	UPROPERTY() TObjectPtr<class UButton> PortraitButton;
	UPROPERTY() TObjectPtr<UBorder> SkillPopup;
	UPROPERTY() TObjectPtr<UTextBlock> SkillText;
	UFUNCTION() void ToggleSkill();
	UFUNCTION() void ClickPortrait();
	UPROPERTY(Transient) TMap<EDiceType,TObjectPtr<UHorizontalBox>> BagEntries;
	UPROPERTY(Transient) TMap<EDiceType,TObjectPtr<UTextBlock>> BagCounts;
	int32 DisplayedScore = 0;
	int32 NameFloatHandle = INDEX_NONE;

	void BuildDefaultLayout();
	void RefreshTexts();
	void ApplyActiveStyle();
	void StartNameFloat();
	void StopNameFloat();
};
