// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceCameraPaneWidget.generated.h"

class UBorder;
class UDicePoolWidget;
class UDiceUIAnimator;
class UImage;
class UMaterialInstanceDynamic;
class UTextBlock;
class UTextureRenderTarget2D;

/**
 * 机位窗（HUD 左下角 = 玩家视角，右上角 = 对手视角）。
 *
 * 画面本体是 ADiceRollTableView 的 SceneCapture RenderTarget，套 M_UI_PaneFrame：
 *   - 圆角遮罩 + 暗角 + 扫描线 + 玻璃调色，避免「直接贴一张 RT」的廉价感；
 *   - 开演时做一段「显影」：Reveal 参数 0→1 + 轻微推镜（0.94→1.0）；
 *   - 非当前行动方自动压暗（SetActive(false)）。
 *
 * 没拿到 RenderTarget 时只显示空窗边框，不会闪白（SrcWeight = 0）。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 机位窗"))
class DICEMINIGAME_API UDiceCameraPaneWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 0 = 玩家视角，1 = 对手视角。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pane")
	int32 PlayerIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pane")
	FText PaneTitle;

	/** 开演动画时长（秒）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pane", meta = (ClampMin = "0.05"))
	float RevealDuration = 0.42f;

	/** 当前绑定的渲染目标（留空时只显示空窗边框）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Pane")
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;

	/** 标题行里的骰池（本轮抽到的骰子），标题文字右边。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pane")
	TSubclassOf<UDicePoolWidget> PoolWidgetClass;

	/** 骰池里的骰子尺寸（明显大于标题文字，保持可读）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pane", meta = (ClampMin = "16.0"))
	float PoolDieSize = 46.f;

	/** 是否在机位窗内部生成骰池（默认关：骰池由 HUD 独立摆放，避免遮挡画面）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pane")
	bool bCreatePool = false;

	/** 内嵌的骰池控件（HUD 通过它刷骰池、绑点击）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Pane")
	TObjectPtr<UDicePoolWidget> Pool;

	UFUNCTION(BlueprintPure, Category = "Pane")
	UDicePoolWidget* GetPool() const { return Pool; }

	/** 绑定渲染目标（ADiceRollTableView 输出的那张）。 */
	UFUNCTION(BlueprintCallable, Category = "Pane")
	void SetRenderTarget(UTextureRenderTarget2D* InRenderTarget);

	UFUNCTION(BlueprintCallable, Category = "Pane")
	void SetPaneTitle(const FText& InTitle);

	/** 开演：显影 + 从 0.94 推到 1.0。 */
	UFUNCTION(BlueprintCallable, Category = "Pane")
	void PlayRollReveal();

	/** 变暗（非当前行动方）。 */
	UFUNCTION(BlueprintCallable, Category = "Pane")
	void SetActive(bool bInActive);

	UFUNCTION(BlueprintPure, Category = "Pane")
	bool IsActive() const { return bActive; }

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Pane")
	TObjectPtr<UImage> CaptureImage;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Pane")
	TObjectPtr<UTextBlock> PaneTitleText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Pane")
	TObjectPtr<UBorder> FrameBorder;

	UFUNCTION(BlueprintImplementableEvent, Category = "Pane")
	void OnRevealPlayed();

	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY()
	TObjectPtr<UDiceUIAnimator> Animator;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PaneMID;

	bool bActive = true;
	float CurrentReveal = 1.f;

	void BuildDefaultLayout();
	/** 把骰池挂到标题文字右边（标题所在的那一行里），蓝图自绘的机位窗也吃这套。 */
	void EnsurePoolWidget();
	void ApplyBrush();
	void ApplyTint(bool bAnimate);
};
