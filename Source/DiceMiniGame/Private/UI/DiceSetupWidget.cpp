// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceSetupWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ComboBoxString.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "DiceMiniGame/Data/DiceCharacterCatalogDataAsset.h"
#include "DiceMiniGame/Data/DiceSetupConfigDataAsset.h"
#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"
#include "DiceMiniGame/Libraries/DiceShapeLibrary.h"
#include "DiceMiniGame/Types/DiceMatchSetup.h"
#include "DiceMiniGame/Libraries/DiceRollLibrary.h"
#include "DiceMiniGame/Libraries/DiceTypeLibrary.h"
#include "DiceMiniGame/Types/DiceSetupSaveGame.h"
#include "DiceMiniGame/UI/DiceSetupSpinWidget.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/DiceUIThemeUtils.h"

namespace DiceSetupPrivate
{
	static constexpr int32 SideCount = 2;

	// SpinId 编码：带上「哪一方」，父控件用一个回调处理所有行
	static constexpr int32 CountSpinBase = 0;			// Side * 1000 + TypeIndex
	static constexpr int32 DrawSpinOffset = 900;		// Side * 1000 + 900
	static constexpr int32 FaceSpinBase = 10000;		// 10000 + Side * 100000 + TypeIndex * 100 + FaceIndex
	static constexpr int32 SideStride = 1000;
	static constexpr int32 MaxFaceWeight = 9;
	static constexpr float RowHeight = 46.f;
}

// ---------------------------------------------------------------- 构建

TSharedRef<SWidget> UDiceSetupWidget::RebuildWidget()
{
	ResolveConfig();

	if (!bLayoutBuilt)
	{
		if (bAutoBuildDefaultLayout && WidgetTree && WidgetTree->RootWidget == nullptr)
		{
			BuildLayout();
		}
		// 否则认为蓝图设计器已经摆好布局，BindWidgetOptional 会自动绑定同名控件
		bLayoutBuilt = true;
	}

	EnsureData();

	RebuildLeftColumn();
	RebuildFaceRows();
	RebuildOptionRows();
	RefreshSummary();
	if (TypeCombo)
	{
		TypeCombo->ClearOptions();
		for (EDiceType Type : DiceTypes)
		{
			TypeCombo->AddOption(UDiceTypeLibrary::GetTypeLabel(Type).ToString());
		}
		TypeCombo->SetSelectedIndex(DiceTypes.IndexOfByKey(SelectedType));
	}
	RefreshSideTabs();

	return Super::RebuildWidget();
}

void UDiceSetupWidget::ResolveCharacterCatalog()
{
	if (CharacterCatalog)
	{
		return;
	}
	CharacterCatalog = LoadObject<UDiceCharacterCatalogDataAsset>(nullptr, UDiceCharacterCatalogDataAsset::GetDefaultAssetPath());
}

void UDiceSetupWidget::ResolveConfig()
{
	ResolveCharacterCatalog();

	if (Config)
	{
		return;
	}
	Config = LoadObject<UDiceSetupConfigDataAsset>(nullptr, UDiceSetupConfigDataAsset::GetDefaultAssetPath());
}

void UDiceSetupWidget::EnsureData()
{
	if (DiceTypes.Num() == 0)
	{
		DiceTypes = DiceType::GetCanonicalTypes();
	}
	if (DiceTypes.Num() == 0)
	{
		DiceTypes = DiceType::GetCanonicalTypes();
	}

	if (Counts.Num() == 0)
	{
		ResetToDefault();
		if (bAutoLoadSavedConfig)
		{
			LoadConfig();
		}

	}
}

void UDiceSetupWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 响应式：横屏左右两栏 / 竖屏上下堆叠
	const FVector2D LocalSize = MyGeometry.GetLocalSize();
	if (LocalSize.Y > KINDA_SMALL_NUMBER)
	{
		const float Aspect = LocalSize.X / LocalSize.Y;
		if (!FMath::IsNearlyEqual(Aspect, LastAspect, 0.02f))
		{
			LastAspect = Aspect;
			ApplyResponsiveLayout(LocalSize);
		}
	}

	// 入场淡入
	if (!bIntroPlayed)
	{
		bIntroPlayed = true;
		if (!Animator)
		{
			Animator = NewObject<UDiceUIAnimator>(this);
		}
		SetRenderOpacity(0.f);
		Animator->Play(DiceUI::Duration(0.28f), EDiceEase::OutCubic, [this](const float Eased)
		{
			SetRenderOpacity(Eased);
		});
	}
}

void UDiceSetupWidget::BuildLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("SetupRoot"));
	WidgetTree->RootWidget = Root;

	TObjectPtr<UMaterialInstanceDynamic> BackgroundMID = nullptr;
	UBorder* Background = DiceUI::MakeMaterialPanel(WidgetTree, TEXT("SetupBackground"), Theme.InkFieldMaterial, BackgroundMID, Theme.InkBlack, 0.f);
	if (Background)
	{
		if (UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Background))
		{
			CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
			CanvasSlot->SetOffsets(FMargin(0.f));
		}
	}

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SetupContent"));
	if (UCanvasPanelSlot* ContentSlot = Root->AddChildToCanvas(Content))
	{
		ContentSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		ContentSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ContentSlot->SetAutoSize(true);
	}

	// ---- 标题 + 玩家/对手页签 ----
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TitleRow"));
	if (UVerticalBoxSlot* RowSlot = Content->AddChildToVerticalBox(TitleRow))
	{
		RowSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		RowSlot->SetHorizontalAlignment(HAlign_Center);
	}

	const FText TitleString = Config ? Config->TitleText : FText::FromString(TEXT("骰局 · 开局设置"));
	UTextBlock* Title = DiceUI::MakeText(WidgetTree, TEXT("SetupTitle"), TitleString, Theme.TotalScoreFontSize, Theme.Gold, true, true);
	TitleRow->AddChildToHorizontalBox(Title);

	UHorizontalBox* Common = WidgetTree->ConstructWidget<UHorizontalBox>();
	Content->AddChildToVerticalBox(Common)->SetHorizontalAlignment(HAlign_Center);
	Common->AddChildToHorizontalBox(DiceUI::MakeText(WidgetTree, TEXT("CommonSettings"), FText::FromString(TEXT("公共设置 · 积分规则")), Theme.HeaderFontSize, Theme.TextDim, true, false))->SetPadding(FMargin(8.f));
	ScoreCombo = WidgetTree->ConstructWidget<UComboBoxString>();
	ScoreCombo->AddOption(TEXT("标准：v × n²"));
	ScoreCombo->AddOption(TEXT("高列软上限：v × n × min(n,3)"));
	ScoreCombo->SetSelectedIndex(ScoreMode == EDiceScoreMode::Standard ? 0 : 1);
	ScoreCombo->OnSelectionChanged.AddDynamic(this, &UDiceSetupWidget::HandleScoreCombo);
	Common->AddChildToHorizontalBox(ScoreCombo);

	UHorizontalBox* SideRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SideRow"));
	if (UVerticalBoxSlot* SideSlot = Content->AddChildToVerticalBox(SideRow))
	{
		SideSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		SideSlot->SetHorizontalAlignment(HAlign_Center);
	}

	auto AddSideTab = [&](FName Name, const TCHAR* Caption)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		Button->SetBackgroundColor(Theme.StoneWarm);
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(150.f);
		Box->SetHeightOverride(44.f);
		Box->AddChild(Button);
		if (UHorizontalBoxSlot* BoxSlot = SideRow->AddChildToHorizontalBox(Box))
		{
			BoxSlot->SetPadding(FMargin(6.f, 0.f, 6.f, 0.f));
		}
		UTextBlock* Label = DiceUI::MakeText(WidgetTree, FName(*FString::Printf(TEXT("%sLabel"), *Name.ToString())), FText::FromString(Caption), Theme.NameFontSize, Theme.TextInk, true, false);
		Button->AddChild(Label);
		if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(Label->Slot))
		{
			ButtonSlot->SetHorizontalAlignment(HAlign_Center);
			ButtonSlot->SetVerticalAlignment(VAlign_Center);
		}
		SideTabs.Add(Button);
		return Button;
	};

	const FString PlayerTabLabel = Config ? Config->PlayerTabText.ToString() : TEXT("玩家");
	const FString OpponentTabLabel = Config ? Config->OpponentTabText.ToString() : TEXT("对手");
	if (UButton* PlayerTab = AddSideTab(TEXT("SidePlayer"), *PlayerTabLabel)) { PlayerTab->OnClicked.AddDynamic(this, &UDiceSetupWidget::HandleSidePlayer); }
	if (UButton* OpponentTab = AddSideTab(TEXT("SideOpponent"), *OpponentTabLabel)) { OpponentTab->OnClicked.AddDynamic(this, &UDiceSetupWidget::HandleSideOpponent); }

	// ---- 主体：横屏 / 竖屏两个容器，按窗口比例切换 ----
	BodyHost = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BodyHost"));
	if (UVerticalBoxSlot* HostSlot = Content->AddChildToVerticalBox(BodyHost))
	{
		HostSlot->SetHorizontalAlignment(HAlign_Center);
	}

	LandscapeBody = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("LandscapeBody"));
	PortraitBody = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PortraitBody"));
	BodyHost->AddChildToVerticalBox(LandscapeBody);

	// ---- 两个面板（内容容器） ----
	UVerticalBox* CountColumn = nullptr;
	auto MakePanel = [&](const TCHAR* PanelName, const float Width, UVerticalBox*& OutColumn)
	{
		UBorder* Panel = DiceUI::MakePanel(WidgetTree, FName(PanelName), Theme.StoneShadow, 14.f, 1.5f, Theme.StoneWarm);
		USizeBox* PanelBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		PanelBox->SetWidthOverride(Width);
		PanelBox->AddChild(Panel);
		OutColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Panel->SetContent(OutColumn);
		return Cast<UWidget>(PanelBox);
	};

	const float LeftWidth = Config ? Config->LeftPanelWidth : 400.f;
	const float RightWidth = Config ? Config->RightPanelWidth : 470.f;

	UVerticalBox* FaceColumnLocal = nullptr;
	LeftPanelBox = MakePanel(TEXT("CountPanel"), LeftWidth, CountColumn);
	LeftColumn = CountColumn;
	RightPanelBox = MakePanel(TEXT("FacePanel"), RightWidth, FaceColumnLocal);
	FaceColumn = FaceColumnLocal;

	// 默认横屏，直接塞进水平容器；竖屏时由 ApplyResponsiveLayout 搬到 PortraitBody
	if (UHorizontalBox* Landscape = Cast<UHorizontalBox>(BodyHost->GetChildAt(0)))
	{
		if (UHorizontalBoxSlot* LeftSlot = Landscape->AddChildToHorizontalBox(LeftPanelBox))
		{
			LeftSlot->SetPadding(FMargin(10.f, 0.f, 10.f, 0.f));
			LeftSlot->SetVerticalAlignment(VAlign_Top);
		}
		if (UHorizontalBoxSlot* RightSlot = Landscape->AddChildToHorizontalBox(RightPanelBox))
		{
			RightSlot->SetPadding(FMargin(10.f, 0.f, 10.f, 0.f));
			RightSlot->SetVerticalAlignment(VAlign_Top);
		}
	}

	// ---- 右栏：骰型页签 + 预设 + 逐面权重 ----
	const FText FaceHeaderString = Config ? Config->FaceHeaderText : FText::FromString(TEXT("各面抽取权重"));
	FaceColumn->AddChildToVerticalBox(DiceUI::MakeText(WidgetTree, TEXT("FaceHeader"), FaceHeaderString, Theme.NameFontSize, Theme.TextBright, true, true));

	TypeCombo = WidgetTree->ConstructWidget<UComboBoxString>();
	FaceColumn->AddChildToVerticalBox(TypeCombo)->SetPadding(FMargin(0.f, 6.f));
	TypeCombo->OnSelectionChanged.AddDynamic(this, &UDiceSetupWidget::HandleTypeCombo);

	PresetCombo = WidgetTree->ConstructWidget<UComboBoxString>();
	FaceColumn->AddChildToVerticalBox(PresetCombo);
	PresetCombo->AddOption(TEXT("应用权重预设…"));
	PresetCombo->AddOption(TEXT("均分"));
	PresetCombo->AddOption(TEXT("1 级"));
	PresetCombo->AddOption(TEXT("2 级"));
	PresetCombo->SetSelectedIndex(0);
	PresetCombo->OnSelectionChanged.AddDynamic(this, &UDiceSetupWidget::HandlePresetCombo);

	FaceScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("FaceScroll"));
	USizeBox* ScrollSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ScrollSize->SetHeightOverride(Config ? Config->FaceScrollHeight : 300.f);
	ScrollSize->AddChild(FaceScroll);
	if (UVerticalBoxSlot* ScrollSlot = FaceColumn->AddChildToVerticalBox(ScrollSize))
	{
		ScrollSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
	}

	// ---- 对局设置（角色 / 格数 / 形状 / 积分规则）----
	{
		UBorder* OptionPanel = DiceUI::MakePanel(WidgetTree, TEXT("OptionPanel"), Theme.StoneShadow, 14.f, 1.5f, Theme.StoneWarm);
		USizeBox* OptionBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("OptionBox"));
		OptionBox->SetWidthOverride(900.f);
		OptionBox->AddChild(OptionPanel);

		OptionsColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("OptionsColumn"));
		OptionPanel->SetContent(OptionsColumn);

		if (UVerticalBoxSlot* OptionSlot = Content->AddChildToVerticalBox(OptionBox))
		{
			OptionSlot->SetPadding(FMargin(0.f, 14.f, 0.f, 0.f));
			OptionSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}

	// ---- 开始 ----
	UButton* StartButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("StartButton"));
	StartButton->SetBackgroundColor(Theme.Gold);
	USizeBox* StartBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	StartBox->SetWidthOverride(340.f);
	StartBox->SetHeightOverride(64.f);
	StartBox->AddChild(StartButton);
	if (UVerticalBoxSlot* StartSlot = Content->AddChildToVerticalBox(StartBox))
	{
		StartSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
		StartSlot->SetHorizontalAlignment(HAlign_Center);
	}
	const FText StartString = Config ? Config->StartButtonText : FText::FromString(TEXT("开始对局"));
	UTextBlock* StartLabel = DiceUI::MakeText(WidgetTree, TEXT("StartLabel"), StartString, Theme.NameFontSize, Theme.TextInk, true, false);
	StartButton->AddChild(StartLabel);
	if (UButtonSlot* StartButtonSlot = Cast<UButtonSlot>(StartLabel->Slot))
	{
		StartButtonSlot->SetHorizontalAlignment(HAlign_Center);
		StartButtonSlot->SetVerticalAlignment(VAlign_Center);
	}
	StartButton->OnClicked.AddDynamic(this, &UDiceSetupWidget::HandleStartClicked);

	// 数据初始化在 EnsureData()（RebuildWidget 里统一调用，BP 自定义布局时同样生效）
}

void UDiceSetupWidget::ApplyResponsiveLayout(const FVector2D& LocalSize)
{
	const float Threshold = Config ? Config->PortraitWidthThreshold : PortraitWidthThreshold;
	const bool bPortrait = LocalSize.X < Threshold || LocalSize.Y > LocalSize.X;
	if (bPortrait == bPortraitLayout && BodyHost && BodyHost->GetChildrenCount() > 0)
	{
		return;
	}

	if (!BodyHost || !LandscapeBody || !PortraitBody || !LeftPanelBox || !RightPanelBox)
	{
		return;
	}

	// 先把两个面板从当前容器摘掉
	LandscapeBody->RemoveChild(LeftPanelBox);
	LandscapeBody->RemoveChild(RightPanelBox);
	PortraitBody->RemoveChild(LeftPanelBox);
	PortraitBody->RemoveChild(RightPanelBox);

	BodyHost->ClearChildren();
	bPortraitLayout = bPortrait;

	if (bPortrait)
	{
		if (UVerticalBoxSlot* LeftSlot = PortraitBody->AddChildToVerticalBox(LeftPanelBox))
		{
			LeftSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
			LeftSlot->SetHorizontalAlignment(HAlign_Center);
		}
		if (UVerticalBoxSlot* RightSlot = PortraitBody->AddChildToVerticalBox(RightPanelBox))
		{
			RightSlot->SetHorizontalAlignment(HAlign_Center);
		}
		BodyHost->AddChildToVerticalBox(PortraitBody);
	}
	else
	{
		if (UHorizontalBoxSlot* LeftSlot = LandscapeBody->AddChildToHorizontalBox(LeftPanelBox))
		{
			LeftSlot->SetPadding(FMargin(10.f, 0.f, 10.f, 0.f));
			LeftSlot->SetVerticalAlignment(VAlign_Top);
		}
		if (UHorizontalBoxSlot* RightSlot = LandscapeBody->AddChildToHorizontalBox(RightPanelBox))
		{
			RightSlot->SetPadding(FMargin(10.f, 0.f, 10.f, 0.f));
			RightSlot->SetVerticalAlignment(VAlign_Top);
		}
		BodyHost->AddChildToVerticalBox(LandscapeBody);
	}
}

UWidget* UDiceSetupWidget::AddSpinRow(UVerticalBox* Parent, const int32 SpinId, const FText& InLabel, const int32 InValue, const int32 InMin, const int32 InMax)
{
	UDiceSetupSpinWidget* Spin = CreateWidget<UDiceSetupSpinWidget>(this, UDiceSetupSpinWidget::StaticClass());
	if (!Spin)
	{
		return nullptr;
	}

	Spin->InitSpin(SpinId, InLabel, InValue, InMin, InMax);
	// 面权重行的标签更长（"D6 · 12 ?"），单独放宽标签列
	if (SpinId >= DiceSetupPrivate::FaceSpinBase)
	{
		Spin->LabelWidth = 132.f;
	}
	Spin->OnValueChanged.AddDynamic(this, &UDiceSetupWidget::HandleSpinChanged);

	// 嵌套 UUserWidget 在父级 RebuildWidget 阶段 desired size 为 0，用固定高度容器兜住
	USizeBox* RowBox = WidgetTree ? WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()) : nullptr;
	UWidget* ChildToAdd = Spin;
	if (RowBox)
	{
		RowBox->SetHeightOverride(DiceSetupPrivate::RowHeight);
		RowBox->AddChild(Spin);
		ChildToAdd = RowBox;
	}

	if (Parent)
	{
		if (UVerticalBoxSlot* RowSlot = Parent->AddChildToVerticalBox(ChildToAdd))
		{
			RowSlot->SetPadding(FMargin(0.f, 2.f, 0.f, 2.f));
		}
	}
	return ChildToAdd;
}

// ---------------------------------------------------------------- 状态

void UDiceSetupWidget::ResetToDefault()
{
	if (DiceTypes.Num() == 0)
	{
		DiceTypes = DiceType::GetCanonicalTypes();
	}

	const FDiceBagConfig FallbackBag = UDiceRollLibrary::MakeDefaultBag();

	Counts.SetNum(DiceSetupPrivate::SideCount);
	Weights.SetNum(DiceSetupPrivate::SideCount);
	DrawCounts.SetNum(DiceSetupPrivate::SideCount);

	for (int32 Side = 0; Side < DiceSetupPrivate::SideCount; ++Side)
	{
		CellCounts[Side] = 9;
		SelectedShapes[Side] = {3, 3, 3};
		const FDiceBagConfig DefaultBag = Config
			? (Side == 0 ? Config->DefaultPlayerBag : Config->DefaultOpponentBag)
			: FallbackBag;

		Counts[Side].Reset();
		Weights[Side].Reset();
		DrawCounts[Side] = FMath::Max(1, DefaultBag.DrawCount);

		for (const EDiceType Type : DiceTypes)
		{
			const int32 Sides = DiceType::GetSides(Type);
			const int32* FoundCount = DefaultBag.TypeCounts.Find(Type);
			Counts[Side].Add(Type, FoundCount ? *FoundCount : 0);

			TArray<int32> FaceValues;
			FaceValues.Init(1, Sides);
			if (const FDiceFaceWeightSet* FoundWeights = DefaultBag.FaceWeights.Find(Type))
			{
				for (int32 FaceIndex = 0; FaceIndex < FMath::Min(Sides, FoundWeights->Weights.Num()); ++FaceIndex)
				{
					FaceValues[FaceIndex] = FMath::RoundToInt(FoundWeights->Weights[FaceIndex]);
				}
			}
			Weights[Side].Add(Type, FaceValues);
		}
	}

	ActiveSide = 0;
	SelectedType = DiceTypes[0];
	MatchSeed = 20261207;
}

FDiceBagConfig UDiceSetupWidget::BuildBagConfig(const int32 Side) const
{
	FDiceBagConfig Bag;
	const int32 Index = FMath::Clamp(Side, 0, DiceSetupPrivate::SideCount - 1);

	Bag.DrawCount = DrawCounts.IsValidIndex(Index) ? FMath::Max(1, DrawCounts[Index]) : 2;

	for (const EDiceType Type : DiceTypes)
	{
		const int32 Count = Counts.IsValidIndex(Index) ? Counts[Index].FindRef(Type) : 0;
		if (Count > 0)
		{
			Bag.TypeCounts.Add(Type, Count);
		}

		FDiceFaceWeightSet WeightSet;
		if (Weights.IsValidIndex(Index))
		{
			if (const TArray<int32>* FaceValues = Weights[Index].Find(Type))
			{
				WeightSet.Weights.Reserve(FaceValues->Num());
				for (const int32 Weight : *FaceValues)
				{
					WeightSet.Weights.Add(static_cast<float>(FMath::Max(0, Weight)));
				}
			}
		}
		Bag.FaceWeights.Add(Type, WeightSet);
	}

	Bag.DrawCount = FMath::Clamp(Bag.DrawCount, 1, FMath::Max(1, Bag.GetPoolSize()));
	return Bag;
}

int32 UDiceSetupWidget::GetTotalDiceCount(const int32 Side) const
{
	int32 Total = 0;
	const int32 Index = FMath::Clamp(Side, 0, DiceSetupPrivate::SideCount - 1);
	if (Counts.IsValidIndex(Index))
	{
		for (const TPair<EDiceType, int32>& Pair : Counts[Index])
		{
			Total += FMath::Max(0, Pair.Value);
		}
	}
	return Total;
}

void UDiceSetupWidget::RequestStart()
{
	SaveConfig();
	OnStartRequested.Broadcast();
}

void UDiceSetupWidget::SelectSide(const int32 Side)
{
	ActiveSide = FMath::Clamp(Side, 0, DiceSetupPrivate::SideCount - 1);
	RebuildLeftColumn();
	RebuildFaceRows();
	RebuildOptionRows();
	RefreshSummary();
	RefreshSideTabs();
}

void UDiceSetupWidget::SelectType(const EDiceType Type)
{
	SelectedType = Type;
	RebuildFaceRows();
	if (TypeCombo)
	{
		TypeCombo->SetSelectedIndex(DiceTypes.IndexOfByKey(Type));
	}
}

void UDiceSetupWidget::SaveConfig() const
{
	UDiceSetupSaveGame* Save = Cast<UDiceSetupSaveGame>(UGameplayStatics::CreateSaveGameObject(UDiceSetupSaveGame::StaticClass()));
	if (!Save)
	{
		return;
	}
	Save->Bags.Reset();
	Save->Bags.Add(BuildBagConfig(0));
	Save->Bags.Add(BuildBagConfig(1));
	Save->MatchSeed = MatchSeed;
	Save->Version = UDiceSetupSaveGame::CurrentVersion;
	UGameplayStatics::SaveGameToSlot(Save, UDiceSetupSaveGame::GetSlotName(), 0);
}

void UDiceSetupWidget::LoadConfig()
{
	if (!UGameplayStatics::DoesSaveGameExist(UDiceSetupSaveGame::GetSlotName(), 0))
	{
		return;
	}

	UDiceSetupSaveGame* Save = Cast<UDiceSetupSaveGame>(UGameplayStatics::LoadGameFromSlot(UDiceSetupSaveGame::GetSlotName(), 0));
	if (!Save || Save->Bags.Num() < 2)
	{
		return;
	}

	Counts.SetNum(DiceSetupPrivate::SideCount);
	Weights.SetNum(DiceSetupPrivate::SideCount);
	DrawCounts.SetNum(DiceSetupPrivate::SideCount);

	for (int32 Side = 0; Side < DiceSetupPrivate::SideCount; ++Side)
	{
		const FDiceBagConfig& Bag = Save->Bags[Side];
		// Migrate the previous stock counts without discarding custom weights or draw count.
		const bool bOldStandard = Save->Version == 1 && Bag.GetPoolSize() == 10
			&& Bag.TypeCounts.FindRef(EDiceType::D6) == 4 && Bag.TypeCounts.FindRef(EDiceType::D8) == 3
			&& Bag.TypeCounts.FindRef(EDiceType::D10) == 2 && Bag.TypeCounts.FindRef(EDiceType::D12) == 1;
		const auto TypeCounts = bOldStandard ? UDiceRollLibrary::MakeDefaultBag().TypeCounts : Bag.TypeCounts;
		Counts[Side].Reset();
		Weights[Side].Reset();
		DrawCounts[Side] = FMath::Max(1, Bag.DrawCount);

		for (const EDiceType Type : DiceTypes)
		{
			const int32 Sides = DiceType::GetSides(Type);
			Counts[Side].Add(Type, TypeCounts.FindRef(Type));

			TArray<int32> FaceValues;
			FaceValues.Init(1, Sides);
			if (const FDiceFaceWeightSet* FoundWeights = Bag.FaceWeights.Find(Type))
			{
				for (int32 FaceIndex = 0; FaceIndex < FMath::Min(Sides, FoundWeights->Weights.Num()); ++FaceIndex)
				{
					FaceValues[FaceIndex] = FMath::RoundToInt(FoundWeights->Weights[FaceIndex]);
				}
			}
			Weights[Side].Add(Type, FaceValues);
		}
	}

	MatchSeed = Save->MatchSeed;
}

// ---------------------------------------------------------------- 刷新

void UDiceSetupWidget::RebuildLeftColumn()
{
	if (!LeftColumn)
	{
		return;
	}

	LeftColumn->ClearChildren();

	const UDiceUIThemeSettings& Theme = DiceUI::Theme();
	const int32 Side = FMath::Clamp(ActiveSide, 0, DiceSetupPrivate::SideCount - 1);

	LeftColumn->AddChildToVerticalBox(DiceUI::MakeText(WidgetTree, TEXT("CountHeader"), FText::FromString(TEXT("骰池数量")), Theme.NameFontSize, Theme.TextBright, true, true));

	for (int32 TypeIndex = 0; TypeIndex < DiceTypes.Num(); ++TypeIndex)
	{
		const EDiceType Type = DiceTypes[TypeIndex];
		const int32 Count = Counts.IsValidIndex(Side) ? Counts[Side].FindRef(Type) : 0;
		const int32 MaxCount = Config ? Config->MaxDiceCountPerType : 12;
		AddSpinRow(LeftColumn, Side * DiceSetupPrivate::SideStride + TypeIndex,
			UDiceTypeLibrary::GetTypeLabel(Type), Count, 0, MaxCount);
	}

	UVerticalBox* DrawBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DrawBox"));
	if (UVerticalBoxSlot* DrawSlot = LeftColumn->AddChildToVerticalBox(DrawBox))
	{
		DrawSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	}
	DrawBox->AddChildToVerticalBox(DiceUI::MakeText(WidgetTree, TEXT("DrawHeader"), FText::FromString(TEXT("每轮抽取")), Theme.NameFontSize, Theme.TextBright, true, true));

	const int32 DrawValue = DrawCounts.IsValidIndex(Side) ? DrawCounts[Side] : 2;
	const int32 MaxDraw = Config ? Config->MaxDiceCountPerType * DiceType::Num() : 12;
	AddSpinRow(DrawBox, Side * DiceSetupPrivate::SideStride + DiceSetupPrivate::DrawSpinOffset, FText::FromString(TEXT("抽取数")), DrawValue, 1, FMath::Max(1, MaxDraw));

	SummaryText = DiceUI::MakeText(WidgetTree, TEXT("SetupSummary"), FText::GetEmpty(), Theme.HeaderFontSize, Theme.TextDim, false, false);
	SummaryText->SetAutoWrapText(true);
	if (UVerticalBoxSlot* SummarySlot = LeftColumn->AddChildToVerticalBox(SummaryText))
	{
		SummarySlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	}
}

void UDiceSetupWidget::RebuildFaceRows()
{
	if (!FaceScroll)
	{
		return;
	}

	FaceScroll->ClearChildren();

	const int32 Side = FMath::Clamp(ActiveSide, 0, DiceSetupPrivate::SideCount - 1);
	const int32 Sides = DiceType::GetSides(SelectedType);
	const TArray<int32>* FaceValues = Weights.IsValidIndex(Side) ? Weights[Side].Find(SelectedType) : nullptr;
	const int32 TypeIndex = FMath::Max(0, DiceTypes.IndexOfByKey(SelectedType));

	for (int32 FaceIndex = 0; FaceIndex < Sides; ++FaceIndex)
	{
		const int32 CurrentValue = FaceValues && FaceValues->IsValidIndex(FaceIndex) ? (*FaceValues)[FaceIndex] : 1;
		const FString LabelText = FString::Printf(TEXT("%s · %d 点"), *UDiceTypeLibrary::GetTypeLabel(SelectedType).ToString(), FaceIndex + 1);

		const int32 SpinId = DiceSetupPrivate::FaceSpinBase
			+ Side * 100000
			+ TypeIndex * 100
			+ FaceIndex;

		const int32 MaxWeight = Config ? Config->MaxFaceWeight : DiceSetupPrivate::MaxFaceWeight;
		UWidget* SpinRow = AddSpinRow(nullptr, SpinId, FText::FromString(LabelText), CurrentValue, 0, MaxWeight);
		if (!SpinRow)
		{
			continue;
		}

		FaceScroll->AddChild(SpinRow);
		if (UScrollBoxSlot* ScrollEntrySlot = Cast<UScrollBoxSlot>(SpinRow->Slot))
		{
			ScrollEntrySlot->SetPadding(FMargin(0.f, 1.f, 0.f, 1.f));
		}
	}
}

void UDiceSetupWidget::RefreshSideTabs()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();
	for (int32 Index = 0; Index < SideTabs.Num(); ++Index)
	{
		if (UButton* Button = SideTabs[Index])
		{
			Button->SetBackgroundColor(Index == ActiveSide ? Theme.Gold : Theme.StoneWarm);
		}
	}
}

void UDiceSetupWidget::RefreshSummary()
{
	if (!SummaryText)
	{
		return;
	}

	const int32 Side = FMath::Clamp(ActiveSide, 0, DiceSetupPrivate::SideCount - 1);
	const int32 Total = GetTotalDiceCount(Side);
	const FDiceBagConfig Bag = BuildBagConfig(Side);

	float ExpectedSum = 0.f;
	int32 WeightedCount = 0;
	if (Counts.IsValidIndex(Side) && Weights.IsValidIndex(Side))
	{
		for (const TPair<EDiceType, int32>& Pair : Counts[Side])
		{
			const int32 Count = FMath::Max(0, Pair.Value);
			if (Count == 0)
			{
				continue;
			}
			const TArray<int32>* FaceValues = Weights[Side].Find(Pair.Key);
			float WeightSum = 0.f;
			float WeightedFaces = 0.f;
			if (FaceValues)
			{
				for (int32 FaceIndex = 0; FaceIndex < FaceValues->Num(); ++FaceIndex)
				{
					const float Weight = static_cast<float>(FMath::Max(0, (*FaceValues)[FaceIndex]));
					WeightSum += Weight;
					WeightedFaces += Weight * static_cast<float>(FaceIndex + 1);
				}
			}
			ExpectedSum += (WeightSum > 0.f ? WeightedFaces / WeightSum : 0.f) * static_cast<float>(Count);
			WeightedCount += Count;
		}
	}

	const float Expected = WeightedCount > 0 ? ExpectedSum / static_cast<float>(WeightedCount) : 0.f;
	const int32 EffectiveDraw = FMath::Clamp(Bag.DrawCount, 1, FMath::Max(1, Bag.GetPoolSize()));

	FString CountLine;
	for (const EDiceType Type : DiceTypes)
	{
		CountLine += FString::Printf(TEXT("%s×%d  "), *UDiceTypeLibrary::GetTypeLabel(Type).ToString(), Counts.IsValidIndex(Side) ? Counts[Side].FindRef(Type) : 0);
	}

	SummaryText->SetText(FText::FromString(FString::Printf(
		TEXT("%s骰袋：%d 枚　每轮抽 %d 枚　单骰期望 %.2f 点\n%s"),
		Side == 0 ? TEXT("玩家") : TEXT("对手"),
		Total, EffectiveDraw, Expected, *CountLine)));
}

// ---------------------------------------------------------------- 交互

void UDiceSetupWidget::HandleSpinChanged(const int32 SpinId, const int32 NewValue)
{
	if (SpinId >= DiceSetupPrivate::FaceSpinBase)
	{
		const int32 Encoded = SpinId - DiceSetupPrivate::FaceSpinBase;
		const int32 Side = Encoded / 100000;
		const int32 Rest = Encoded % 100000;
		const int32 TypeIndex = Rest / 100;
		const int32 FaceIndex = Rest % 100;

		if (Weights.IsValidIndex(Side) && DiceTypes.IsValidIndex(TypeIndex))
		{
			if (TArray<int32>* FaceValues = Weights[Side].Find(DiceTypes[TypeIndex]))
			{
				if (FaceValues->IsValidIndex(FaceIndex))
				{
					const int32 MaxWeight = Config ? Config->MaxFaceWeight : DiceSetupPrivate::MaxFaceWeight;
					(*FaceValues)[FaceIndex] = FMath::Clamp(NewValue, 0, MaxWeight);
				}
			}
		}
	}
	else
	{
		const int32 Side = SpinId / DiceSetupPrivate::SideStride;
		const int32 Local = SpinId % DiceSetupPrivate::SideStride;

		if (DrawCounts.IsValidIndex(Side) && Local == DiceSetupPrivate::DrawSpinOffset)
		{
			DrawCounts[Side] = FMath::Max(1, NewValue);
		}
		else if (Counts.IsValidIndex(Side) && DiceTypes.IsValidIndex(Local))
		{
			Counts[Side].Add(DiceTypes[Local], FMath::Max(0, NewValue));
		}
	}

	RefreshSummary();
}

void UDiceSetupWidget::HandleSidePlayer() { SelectSide(0); }
void UDiceSetupWidget::HandleSideOpponent() { SelectSide(1); }

void UDiceSetupWidget::HandleTypeCombo(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (SelectionType != ESelectInfo::Direct && DiceTypes.IsValidIndex(TypeCombo->GetSelectedIndex()))
	{
		SelectType(DiceTypes[TypeCombo->GetSelectedIndex()]);
	}
}

void UDiceSetupWidget::HandlePresetCombo(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	const int32 Index = PresetCombo->GetSelectedIndex();
	if (SelectionType != ESelectInfo::Direct && Index > 0)
	{
		ApplyPresetToSelected(Index - 1);
		PresetCombo->SetSelectedIndex(0); // 手动修改后仍可重复应用同一预设。
	}
}

void UDiceSetupWidget::ApplyPresetToSelected(const int32 Level)
{
	const int32 Side = FMath::Clamp(ActiveSide, 0, DiceSetupPrivate::SideCount - 1);
	if (!Weights.IsValidIndex(Side))
	{
		return;
	}

	TArray<int32>* FaceValues = Weights[Side].Find(SelectedType);
	if (!FaceValues)
	{
		return;
	}

	const int32 Sides = DiceType::GetSides(SelectedType);
	FaceValues->SetNum(Sides);
	for (int32 FaceIndex = 0; FaceIndex < Sides; ++FaceIndex)
	{
		float Value = 1.f;
		if (Level == 1)
		{
			Value = static_cast<float>(FaceIndex + 1);
		}
		else if (Level == 2)
		{
			Value = static_cast<float>((FaceIndex + 1) * (FaceIndex + 1));
		}
		const int32 MaxWeight = Config ? Config->MaxFaceWeight : DiceSetupPrivate::MaxFaceWeight;
		(*FaceValues)[FaceIndex] = FMath::Clamp(FMath::RoundToInt(Value), 0, MaxWeight);
	}

	RebuildFaceRows();
	RefreshSummary();
}

void UDiceSetupWidget::HandleStartClicked()
{
	RequestStart();
}

// ---------------------------------------------------------------- 对局设置（角色 / 格数 / 形状 / 积分）

void UDiceSetupWidget::SetGameMode(const EDiceGameModeType InMode)
{
	GameMode = InMode;
}

FDiceMatchSetup UDiceSetupWidget::BuildMatchSetup() const
{
	FDiceMatchSetup Setup;
	Setup.GameMode = GameMode;
	Setup.PlayerCharacterIndex = CharacterIndices[0];
	Setup.OpponentCharacterIndex = CharacterIndices[1];
	Setup.PlayerCells = CellCounts[0];
	Setup.OpponentCells = CellCounts[1];
	Setup.PlayerShape = SelectedShapes[0];
	Setup.OpponentShape = SelectedShapes[1];
	Setup.ScoreMode = ScoreMode;
	Setup.AiLevel = AiLevel;
	Setup.MatchSeed = MatchSeed;
	return Setup;
}

void UDiceSetupWidget::ApplyCharacterToSide(const int32 Side, const int32 CharacterIndex)
{
	if (!CharacterCatalog || !CharacterCatalog->Characters.IsValidIndex(CharacterIndex))
	{
		return;
	}
	if (Side < 0 || Side >= DiceSetupPrivate::SideCount)
	{
		return;
	}

	const FDiceCharacterDefinition& Character = CharacterCatalog->Characters[CharacterIndex];
	CharacterIndices[Side] = CharacterIndex;

	Counts[Side].Reset();
	Weights[Side].Reset();
	DrawCounts[Side] = FMath::Max(1, Character.Bag.DrawCount);

	for (const EDiceType Type : DiceTypes)
	{
		const int32 Sides = DiceType::GetSides(Type);
		Counts[Side].Add(Type, Character.Bag.TypeCounts.FindRef(Type));

		TArray<int32> FaceValues;
		FaceValues.Init(1, Sides);
		if (const FDiceFaceWeightSet* FoundWeights = Character.Bag.FaceWeights.Find(Type))
		{
			for (int32 FaceIndex = 0; FaceIndex < FMath::Min(Sides, FoundWeights->Weights.Num()); ++FaceIndex)
			{
				FaceValues[FaceIndex] = FMath::RoundToInt(FoundWeights->Weights[FaceIndex]);
			}
		}
		Weights[Side].Add(Type, FaceValues);
	}

	if (Character.DefaultShape.Num() > 0)
	{
		SelectedShapes[Side] = Character.DefaultShape;
		int32 Total = 0;
		for (const int32 Height : Character.DefaultShape)
		{
			Total += Height;
		}
		CellCounts[Side] = FMath::Max(1, Total);
	}
	else
	{
		ResetShapeForSide(Side);
	}
}

void UDiceSetupWidget::ResetShapeForSide(const int32 Side)
{
	if (Side < 0 || Side >= DiceSetupPrivate::SideCount)
	{
		return;
	}
	const TArray<FDiceBoardShape> Shapes = UDiceShapeLibrary::GenerateShapes(CellCounts[Side]);
	SelectedShapes[Side] = Shapes.Num() > 0 ? Shapes[0].ColumnHeights : TArray<int32>{ 3, 3, 3 };
}

void UDiceSetupWidget::RebuildOptionRows()
{
	if (!OptionsColumn)
	{
		return;
	}

	OptionsColumn->ClearChildren();
	CharacterCombo = nullptr;
	CellsCombo = nullptr;
	ShapeCombo = nullptr;
	AiCombo = nullptr;

	const UDiceUIThemeSettings& Theme = DiceUI::Theme();
	const int32 Side = FMath::Clamp(ActiveSide, 0, DiceSetupPrivate::SideCount - 1);

	auto MakeRow = [&](const TCHAR* RowName, const TCHAR* Title, float ComboWidth)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), RowName);
		if (UVerticalBoxSlot* RowSlot = OptionsColumn->AddChildToVerticalBox(Row))
		{
			RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 4.f));
		}

		UTextBlock* RowLabel = DiceUI::MakeText(WidgetTree, FName(*FString::Printf(TEXT("%sLabel"), RowName)),
			FText::FromString(Title), Theme.HeaderFontSize, Theme.TextDim, true, false);
		if (USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()))
		{
			LabelBox->SetWidthOverride(96.f);
			LabelBox->AddChild(RowLabel);
			if (UHorizontalBoxSlot* RowLabelSlot = Row->AddChildToHorizontalBox(LabelBox))
			{
				RowLabelSlot->SetVerticalAlignment(VAlign_Center);
			}
		}

		UComboBoxString* Combo = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), FName(*FString::Printf(TEXT("%sCombo"), RowName)));
		USizeBox* ComboBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ComboBox->SetWidthOverride(ComboWidth);
		ComboBox->SetHeightOverride(42.f);
		ComboBox->AddChild(Combo);
		if (UHorizontalBoxSlot* ComboSlot = Row->AddChildToHorizontalBox(ComboBox))
		{
			ComboSlot->SetVerticalAlignment(VAlign_Center);
		}
		return Combo;
	};

	// 1) 角色下拉
	CharacterCombo = MakeRow(TEXT("RowCharacter"), TEXT("角色"), 360.f);
	if (CharacterCatalog && CharacterCombo)
	{
		for (const FDiceCharacterDefinition& Character : CharacterCatalog->Characters)
		{
			CharacterCombo->AddOption(FString::Printf(TEXT("%s · %s"), *Character.DisplayName.ToString(), *Character.Tagline.ToString()));
		}
		if (CharacterCatalog->Characters.IsValidIndex(CharacterIndices[Side]))
		{
			CharacterCombo->SetSelectedIndex(CharacterIndices[Side]);
		}
		CharacterCombo->OnSelectionChanged.AddDynamic(this, &UDiceSetupWidget::HandleCharacterCombo);
	}

	// 2) 格数下拉
	CellsCombo = MakeRow(TEXT("RowCells"), TEXT("棋盘格数"), 200.f);
	if (CellsCombo)
	{
		const TArray<int32> Supported = UDiceShapeLibrary::GetSupportedCellCounts();
		for (const int32 Cells : Supported)
		{
			CellsCombo->AddOption(FString::Printf(TEXT("%d 格（%d 列）"), Cells, UDiceShapeLibrary::GetColumnCountForCells(Cells)));
		}
		CellsCombo->SetSelectedIndex(Supported.IndexOfByKey(CellCounts[Side]));
		CellsCombo->OnSelectionChanged.AddDynamic(this, &UDiceSetupWidget::HandleCellsCombo);
	}

	// 3) 形状下拉
	ShapeCombo = MakeRow(TEXT("RowShape"), TEXT("棋盘形状"), 360.f);
	if (ShapeCombo)
	{
		const TArray<FDiceBoardShape> Shapes = UDiceShapeLibrary::GenerateShapes(CellCounts[Side]);
		for (const FDiceBoardShape& Shape : Shapes)
		{
			ShapeCombo->AddOption(UDiceScoreLibrary::MakeShapeLabel(Shape.ColumnHeights));
		}
		const int32 SelectedShapeIndex = Shapes.IndexOfByPredicate([&](const FDiceBoardShape& Shape)
		{
			return Shape.ColumnHeights == SelectedShapes[Side];
		});
		ShapeCombo->SetSelectedIndex(SelectedShapeIndex >= 0 ? SelectedShapeIndex : 0);
		ShapeCombo->OnSelectionChanged.AddDynamic(this, &UDiceSetupWidget::HandleShapeCombo);
	}

	if (Side == 1 && GameMode == EDiceGameModeType::SinglePlayerAI)
	{
		AiCombo = MakeRow(TEXT("RowAi"), TEXT("AI 强度"), 200.f);
		for (const TCHAR* Label : {TEXT("简单"), TEXT("普通"), TEXT("困难")}) AiCombo->AddOption(Label);
		AiCombo->SetSelectedIndex(static_cast<int32>(AiLevel));
		AiCombo->OnSelectionChanged.AddDynamic(this, &UDiceSetupWidget::HandleAiCombo);
	}

	// 被动 / 技能摘要
	if (CharacterCatalog && CharacterCatalog->Characters.IsValidIndex(CharacterIndices[Side]))
	{
		const FDiceCharacterDefinition& Character = CharacterCatalog->Characters[CharacterIndices[Side]];

		TArray<FString> SkillParts;
		for (const FDiceSkillDefinition& Skill : Character.Skills)
		{
			SkillParts.Add(FString::Printf(TEXT("%s%s"), Skill.bActive ? TEXT("[主动] ") : TEXT("[被动] "), *Skill.Name.ToString()));
		}

		const FString Summary = FString::Printf(TEXT("%s　｜　%s　｜　技能：%s"),
			*Character.Tagline.ToString(),
			*Character.MakePassiveSummary().ToString(),
			*(SkillParts.Num() > 0 ? FString::Join(SkillParts, TEXT("、")) : TEXT("无")));

		UTextBlock* PassiveText = DiceUI::MakeText(WidgetTree, TEXT("PassiveSummary"), FText::FromString(Summary), Theme.LogFontSize, Theme.TextDim, false, false);
		PassiveText->SetAutoWrapText(true);
		if (UVerticalBoxSlot* PassiveSlot = OptionsColumn->AddChildToVerticalBox(PassiveText))
		{
			PassiveSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
		}
	}
}

// ---------------------------------------------------------------- 下拉菜单回调

void UDiceSetupWidget::HandleCharacterCombo(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (!CharacterCombo || SelectionType == ESelectInfo::Direct)
	{
		return;
	}
	ApplyCharacterToSide(FMath::Clamp(ActiveSide, 0, DiceSetupPrivate::SideCount - 1), CharacterCombo->GetSelectedIndex());
	RebuildLeftColumn();
	RebuildFaceRows();
	RebuildOptionRows();
	RefreshSummary();
}

void UDiceSetupWidget::HandleCellsCombo(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (!CellsCombo || SelectionType == ESelectInfo::Direct)
	{
		return;
	}
	const int32 Side = FMath::Clamp(ActiveSide, 0, DiceSetupPrivate::SideCount - 1);
	const TArray<int32> Supported = UDiceShapeLibrary::GetSupportedCellCounts();
	const int32 Index = CellsCombo->GetSelectedIndex();
	if (Supported.IsValidIndex(Index))
	{
		CellCounts[Side] = Supported[Index];
		ResetShapeForSide(Side);
	}
	RebuildOptionRows();
	RefreshSummary();
}

void UDiceSetupWidget::HandleShapeCombo(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (!ShapeCombo || SelectionType == ESelectInfo::Direct)
	{
		return;
	}
	const int32 Side = FMath::Clamp(ActiveSide, 0, DiceSetupPrivate::SideCount - 1);
	const TArray<FDiceBoardShape> Shapes = UDiceShapeLibrary::GenerateShapes(CellCounts[Side]);
	const int32 Index = ShapeCombo->GetSelectedIndex();
	if (Shapes.IsValidIndex(Index))
	{
		SelectedShapes[Side] = Shapes[Index].ColumnHeights;
	}
	RefreshSummary();
}

void UDiceSetupWidget::HandleAiCombo(FString Item, ESelectInfo::Type Source)
{
	if (AiCombo && Source != ESelectInfo::Direct && AiCombo->GetSelectedIndex() >= 0)
		AiLevel = static_cast<EDiceAiLevel>(AiCombo->GetSelectedIndex());
}

void UDiceSetupWidget::HandleScoreCombo(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (!ScoreCombo || SelectionType == ESelectInfo::Direct)
	{
		return;
	}
	ScoreMode = ScoreCombo->GetSelectedIndex() == 0 ? EDiceScoreMode::Standard : EDiceScoreMode::SoftCap;
	RefreshSummary();
}

