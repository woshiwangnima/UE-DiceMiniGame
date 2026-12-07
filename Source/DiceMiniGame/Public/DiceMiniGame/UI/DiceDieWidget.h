// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Enums/DicePreviewState.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceDieWidget.generated.h"

class UBorder;
class UDiceUIAnimator;
class UImage;
class UMaterialInstanceDynamic;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDiceDieClickedSignature, UDiceDieWidget*, DieWidget);

/**
 * 单个骰子格（空位与已占用共用）。
 *
 * 外观（材质 M_UI_DieTile）：
 *   - 圆角骨面 + 墨边 + 纸纹噪点，颜色按骰型着色（GDD 12.4 的可访问性配色）；
 *   - 预览状态靠外发光（Legal 绿 / Doomed 红 / Immune 金）呼吸；
 *   - 落骰有砸入动效（缩放 + 旋转 + 过冲），被摧毁有收缩淡出动效。
 *
 * 性能：动效只在需要时挂一次 FTSTicker（见 UDiceUIAnimator），空闲时不 tick。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 骰子格"))
class DICEMINIGAME_API UDiceDieWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	EDiceType DiceType = EDiceType::D6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	int32 Face = 1;

	/** 底部免疫标记（右下角金色「免」）。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	bool bBottomImmune = false;
	bool bLocked = false, bAnchored = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	bool bEmptySlot = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice")
	EDicePreviewState PreviewState = EDicePreviewState::None;

	/** 是否响应点击（骰池里的骰子要开，棋盘上的格子关）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	bool bClickable = false;

	/** 是否显示中间的大点数（骰袋里的「骰子图标」关掉它，只留骰型/颜色）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	bool bShowFaceLabel = true;

	/** 是否显示左上角的骰型角标（小尺寸格子关掉，否则字会糊成一团）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dice")
	bool bShowTypeLabel = true;

	/** 被选中（骰池里当前选中的一枚）。 */
	UPROPERTY(BlueprintReadOnly, Category = "Dice")
	bool bSelected = false;

	UPROPERTY(BlueprintAssignable, Category = "Dice")
	FDiceDieClickedSignature OnDieClicked;

	/** 落骰砸入时触发（蓝图挂音效/顿帧）。 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice")
	void OnDieSlammed();

	/** 设置一枚骰子（默认带砸入动效）。 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void SetDie(EDiceType InType, int32 InFace, bool bInBottomImmune = false, bool bAnimate = true);

	/** 清空成空格（已占用时带收缩动效）。 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void ClearDie(bool bAnimate = true);

	UFUNCTION(BlueprintCallable, Category = "Dice")
	void SetPreviewState(EDicePreviewState InState);

	UFUNCTION(BlueprintCallable, Category = "Dice")
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintPure, Category = "Dice")
	bool HasDie() const { return !bEmptySlot; }

	/** "D8·7"；空格返回空文本。 */
	UFUNCTION(BlueprintPure, Category = "Dice")
	FText GetLabel() const;

	/** 立即复位渲染变换（重建/复用格子时用）。 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void ResetVisualTransform();
	void FlashProtection();

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Dice")
	TObjectPtr<UTextBlock> TypeText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Dice")
	TObjectPtr<UTextBlock> FaceText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Dice")
	TObjectPtr<UTextBlock> BadgeText;

	/** 蓝图自己摆的底板（可选）。没摆时 C++ 会建一个套材质的 Image。 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Dice")
	TObjectPtr<UBorder> Frame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Dice")
	TObjectPtr<UImage> TileImage;

	/** 蓝图里做落骰/摧毁/免疫动效。 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice")
	void OnDieRefreshed();

	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UPROPERTY()
	TObjectPtr<UDiceUIAnimator> Animator;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> TileMID;

	int32 PulseHandle = INDEX_NONE;
	FLinearColor CurrentFill = FLinearColor::White;

	void BuildDefaultLayout();
	void RefreshVisuals();
	void RefreshPulse();
	void PlaySlam();
	void PlayDestroy();
	FLinearColor ResolveFillColor() const;
};
