// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DiceMiniGame/Enums/DiceAiLevel.h"
#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Enums/DiceGameModeType.h"
#include "DiceMiniGame/Enums/DiceScoreMode.h"
#include "DiceMiniGame/Enums/DiceType.h"
#include "DiceMiniGame/Types/DiceBagConfig.h"
#include "DiceSetupWidget.generated.h"

class UButton;
class UComboBoxString;
class UDiceCharacterCatalogDataAsset;
class UDiceOptionButtonWidget;
class UDiceSetupConfigDataAsset;
class UDiceSetupSpinWidget;
class UDiceUIAnimator;
class UHorizontalBox;
class UScrollBox;
class UTextBlock;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDiceSetupStartSignature);

/**
 * 开局设置界面（对齐 WSW 原型：携带骰子数量 / 各骰型逐面权重 / 每轮抽取数）。
 *
 * - 顶部页签切换「玩家 / 对手」，两套骰袋分别配置；
 * - 左栏：各骰型携带数量 + 每轮抽取 + 骰袋汇总（总数 / 期望点数）；
 * - 右栏：骰型下拉 + 均分/1 级/2 级权重预设下拉 + 该骰型逐面权重（可滚动）；
 * - 响应式：横屏左右两栏，竖屏（宽度 < 高度）自动改为上下堆叠；
 * - 配置写入 SaveGame（槽位 DiceSetup），下次打开记住上次设置。
 *
 * 布局由 C++ 默认拼接（与 HUD 一致），WBP 子类可直接用或换设计器布局。
 */
UCLASS(Blueprintable, meta = (DisplayName = "Dice 开局设置"))
class DICEMINIGAME_API UDiceSetupWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 可配置的骰型（默认规范集合 D6/D8/D10/D12）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	TArray<EDiceType> DiceTypes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	int32 MatchSeed = 20261207;

	/** 设置项配置（骰型清单/默认骰袋/上限/文案）。留空自动加载 DA_DiceSetupConfig。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	TObjectPtr<UDiceSetupConfigDataAsset> Config;

	/** true = C++ 拼默认布局；false = 用蓝图设计器布局（同名 BindWidget 控件会被自动绑定）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	bool bAutoBuildDefaultLayout = true;

	/** 打开时读取上次保存的配置。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	bool bAutoLoadSavedConfig = true;

	/** 竖屏断点：可用宽度 < 该值 或 高度 > 宽度 时改为上下堆叠。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	float PortraitWidthThreshold = 900.f;

	/** 角色目录（留空自动加载 DA_DiceCharacters）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setup")
	TObjectPtr<UDiceCharacterCatalogDataAsset> CharacterCatalog;

	UPROPERTY(BlueprintAssignable, Category = "Setup")
	FDiceSetupStartSignature OnStartRequested;

	/** 由模式选择界面传入（单人 AI / 双人同屏 / 局域网）。 */
	UFUNCTION(BlueprintCallable, Category = "Setup")
	void SetGameMode(EDiceGameModeType InMode);

	/** 汇总本局设置（角色 / 格数 / 形状 / 积分）。骰袋用 BuildBagConfig(Side) 单独取。 */
	UFUNCTION(BlueprintCallable, Category = "Setup")
	FDiceMatchSetup BuildMatchSetup() const;

	UFUNCTION(BlueprintCallable, Category = "Setup")
	void ResetToDefault();

	/** 0 = 玩家，1 = 对手。 */
	UFUNCTION(BlueprintCallable, Category = "Setup")
	FDiceBagConfig BuildBagConfig(int32 Side) const;

	UFUNCTION(BlueprintPure, Category = "Setup")
	FDiceBagConfig GetPlayerBag() const { return BuildBagConfig(0); }

	UFUNCTION(BlueprintPure, Category = "Setup")
	FDiceBagConfig GetOpponentBag() const { return BuildBagConfig(1); }

	UFUNCTION(BlueprintCallable, Category = "Setup")
	void RequestStart();

	UFUNCTION(BlueprintPure, Category = "Setup")
	int32 GetTotalDiceCount(int32 Side) const;

	UFUNCTION(BlueprintPure, Category = "Setup")
	int32 GetActiveSide() const { return ActiveSide; }

	/** 切换正在编辑的一方。 */
	UFUNCTION(BlueprintCallable, Category = "Setup")
	void SelectSide(int32 Side);

	UFUNCTION(BlueprintCallable, Category = "Setup")
	void SelectType(EDiceType Type);

	/** 写入 SaveGame 槽位。 */
	UFUNCTION(BlueprintCallable, Category = "Setup")
	void SaveConfig() const;

	/** 从 SaveGame 槽位读取（没有就保持当前值）。 */
	UFUNCTION(BlueprintCallable, Category = "Setup")
	void LoadConfig();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void HandleSpinChanged(int32 SpinId, int32 NewValue);

	UFUNCTION()
	void HandleSidePlayer();
	UFUNCTION()
	void HandleSideOpponent();

	UFUNCTION()
	void HandleTypeCombo(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void HandlePresetCombo(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandleStartClicked();


	// ---- 下拉菜单回调（角色 / 格数 / 形状 / 积分规则） ----
	UFUNCTION()
	void HandleCharacterCombo(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandleCellsCombo(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandleShapeCombo(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandleScoreCombo(FString SelectedItem, ESelectInfo::Type SelectionType);

	// ---- 蓝图可接管的数据槽（WBP 摆同名控件即自动绑定，bAutoBuildDefaultLayout=false 时生效） ----

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Setup")
	TObjectPtr<UVerticalBox> LeftColumn;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Setup")
	TObjectPtr<UVerticalBox> FaceColumn;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Setup")
	TObjectPtr<UScrollBox> FaceScroll;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Setup")
	TObjectPtr<UTextBlock> SummaryText;

private:
	void ResolveConfig();
	void ResolveCharacterCatalog();
	void EnsureData();
	void RebuildOptionRows();
	void ApplyCharacterToSide(int32 Side, int32 CharacterIndex);
	void ResetShapeForSide(int32 Side);
	void BuildLayout();
	void RebuildLeftColumn();
	void RebuildFaceRows();
	void RefreshSummary();
	void RefreshSideTabs();
	void ApplyResponsiveLayout(const FVector2D& LocalSize);
	void ApplyPresetToSelected(int32 Level);

	UWidget* AddSpinRow(UVerticalBox* Parent, int32 SpinId, const FText& InLabel, int32 InValue, int32 InMin, int32 InMax);

	UPROPERTY()
	TObjectPtr<UDiceUIAnimator> Animator;

	UPROPERTY()
	TObjectPtr<UVerticalBox> OptionsColumn;

	UPROPERTY()
	TObjectPtr<UComboBoxString> CharacterCombo;

	UPROPERTY()
	TObjectPtr<UComboBoxString> CellsCombo;

	UPROPERTY()
	TObjectPtr<UComboBoxString> ShapeCombo;

	UPROPERTY()
	TObjectPtr<UComboBoxString> ScoreCombo;
	UPROPERTY() TObjectPtr<UComboBoxString> AiCombo;
	UFUNCTION() void HandleAiCombo(FString Item, ESelectInfo::Type Source);

	UPROPERTY()
	TObjectPtr<UVerticalBox> BodyHost;

	UPROPERTY()
	TObjectPtr<UHorizontalBox> LandscapeBody;

	UPROPERTY()
	TObjectPtr<UVerticalBox> PortraitBody;

	UPROPERTY()
	TObjectPtr<UWidget> LeftPanelBox;

	UPROPERTY()
	TObjectPtr<UWidget> RightPanelBox;

	UPROPERTY()
	TArray<TObjectPtr<UButton>> SideTabs;

	UPROPERTY()
	TObjectPtr<UComboBoxString> TypeCombo;

	UPROPERTY()
	TObjectPtr<UComboBoxString> PresetCombo;

	/** 两套配置：[0] 玩家，[1] 对手。 */
	TArray<TMap<EDiceType, int32>> Counts;
	TArray<TMap<EDiceType, TArray<int32>>> Weights;
	TArray<int32> DrawCounts;

	int32 ActiveSide = 0;
	EDiceType SelectedType = EDiceType::D6;

	// ---- 对局设置状态（每方一套） ----
	EDiceGameModeType GameMode = EDiceGameModeType::SinglePlayerAI;
	EDiceScoreMode ScoreMode = EDiceScoreMode::Standard;
	EDiceAiLevel AiLevel = EDiceAiLevel::Normal;
	int32 CharacterIndices[2] = { 0, 0 };
	int32 CellCounts[2] = { 9, 9 };
	TArray<int32> SelectedShapes[2];
	bool bLayoutBuilt = false;
	bool bIntroPlayed = false;
	bool bPortraitLayout = false;
	float LastAspect = 0.f;
};
