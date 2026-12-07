// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceHUDWidget.h"
#include "DiceMiniGame/UI/DiceColumnWidget.h"
#include "DiceMiniGame/UI/DiceDieWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"
#include "DiceMiniGame/UI/DiceBoardWidget.h"
#include "DiceMiniGame/UI/DiceCameraPaneWidget.h"
#include "DiceMiniGame/UI/DiceCharacterPlateWidget.h"
#include "DiceMiniGame/UI/DicePoolWidget.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "DiceUIThemeUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace DiceHUDPrivate
{
	/** 把控件按「归一化矩形」摆进 CanvasPanel。 */
	static UCanvasPanelSlot* Place(UCanvasPanel* Canvas, UWidget* Widget, const FAnchors& Anchors, const FMargin& Offsets, const int32 ZOrder = 0)
	{
		if (!Canvas || !Widget)
		{
			return nullptr;
		}

		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
		if (!Slot)
		{
			return nullptr;
		}

		Slot->SetAnchors(Anchors);
		Slot->SetOffsets(Offsets);
		Slot->SetAlignment(FVector2D(0.f, 0.f));
		Slot->SetZOrder(ZOrder);
		return Slot;
	}

	static USpacer* AddFillSpacer(UHorizontalBox* Row)
	{
		if (!Row)
		{
			return nullptr;
		}
		USpacer* Spacer = NewObject<USpacer>(Row);
		Spacer->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UHorizontalBoxSlot* PanelSlot11 = Row->AddChildToHorizontalBox(Spacer))
		{
			PanelSlot11->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		return Spacer;
	}

	static void AddRowChild(UHorizontalBox* Row, UWidget* Child, const FMargin& Padding = FMargin(0.f), const ESlateSizeRule::Type SizeRule = ESlateSizeRule::Automatic)
	{
		if (!Row || !Child)
		{
			return;
		}
		if (UHorizontalBoxSlot* PanelSlot12 = Row->AddChildToHorizontalBox(Child))
		{
			PanelSlot12->SetPadding(Padding);
			PanelSlot12->SetVerticalAlignment(VAlign_Center);
			if (SizeRule == ESlateSizeRule::Fill)
			{
				PanelSlot12->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}
		}
	}
}

void UDiceHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!Animator)
	{
		Animator = NewObject<UDiceUIAnimator>(this, TEXT("HUDAnimator"));
	}
}

TSharedRef<SWidget> UDiceHUDWidget::RebuildWidget()
{
	if (bAutoBuildDefaultLayout && WidgetTree && DiceUI::IsTreeEmpty(WidgetTree))
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UDiceHUDWidget::BuildDefaultLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	// 蓝图里配的子控件类只在「允许皮肤」时使用，否则一律用 C++ 原生类，
	// 避免旧 WBP 的设计器布局把新外观整体绕过。
	TSubclassOf<UDiceBoardWidget> BoardClass = bUseNativeChildWidgets ? TSubclassOf<UDiceBoardWidget>() : BoardWidgetClass;
	TSubclassOf<UDicePoolWidget> PoolClass = bUseNativeChildWidgets ? TSubclassOf<UDicePoolWidget>() : PoolWidgetClass;
	TSubclassOf<UDiceCharacterPlateWidget> PlateClass = bUseNativeChildWidgets ? TSubclassOf<UDiceCharacterPlateWidget>() : PlateWidgetClass;
	const TSubclassOf<UDiceCameraPaneWidget> PaneClass = PaneWidgetClass ? PaneWidgetClass : TSubclassOf<UDiceCameraPaneWidget>(UDiceCameraPaneWidget::StaticClass());

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDRoot"));
	// 根节点自身不参与命中测试，但子控件照常可点（标准做法）
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	// ------------------------------------------------------------------ 背景
	BackgroundImage = DiceUI::MakeMaterialImage(WidgetTree, TEXT("InkField"), Theme.InkFieldMaterial, BackgroundMID, Theme.InkBlack);
	DiceHUDPrivate::Place(Root, BackgroundImage, FAnchors(0.f, 0.f, 1.f, 1.f), FMargin(0.f), 0);

	if (BackgroundMID)
	{
		// 血墨边框收窄一点：全屏铺时 0.4 会吃掉太多画面，0.22 才是参考图那种「边上有肉」的感觉
		BackgroundMID->SetScalarParameterValue(TEXT("EdgeWidth"), 0.22f);
		BackgroundMID->SetVectorParameterValue(TEXT("CenterColor"), Theme.InkBlack);
		BackgroundMID->SetVectorParameterValue(TEXT("InkColor"), Theme.InkRed);
	}

	// ------------------------------------------------------------ 中央石板
	SlabPanel = DiceUI::MakeMaterialPanel(WidgetTree, TEXT("Slab"), Theme.SlabMaterial, SlabMID, Theme.StoneWarm, 0.f);
	if (SlabPanel)
	{
		SlabPanel->SetPadding(FMargin(40.f, 22.f, 40.f, 22.f));
		// 石板上下都出血（参考图里石板是顶到画面外的）
		DiceHUDPrivate::Place(Root, SlabPanel, FAnchors(0.325f, -0.02f, 0.675f, 1.02f), FMargin(0.f), 1);
	}

	RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SlabBox"));
	if (SlabPanel)
	{
		SlabPanel->SetContent(RootBox);
	}

	Background = SlabPanel;

	// ---- 对手棋盘（上，向上堆：棋子在石板中缝往上长） ----
	OpponentBoard = CreateWidget<UDiceBoardWidget>(this, BoardClass ? BoardClass.Get() : UDiceBoardWidget::StaticClass());
	if (OpponentBoard && RootBox)
	{
		OpponentBoard->StackDirection = EDiceStackDirection::Up;
		OpponentBoard->PlayerIndex = 1;
		OpponentBoard->CellSize = Theme.CellSize;
		OpponentBoard->CellGap = Theme.CellGap;
		OpponentBoard->ColumnSpacing = Theme.ColumnSpacing;
		if (UVerticalBoxSlot* PanelSlot13 = RootBox->AddChildToVerticalBox(OpponentBoard))
		{
			PanelSlot13->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			PanelSlot13->SetHorizontalAlignment(HAlign_Center);
			PanelSlot13->SetVerticalAlignment(VAlign_Bottom);
		}
		OpponentBoard->OnColumnHover.AddUObject(this, &UDiceHUDWidget::HandleColumnHover);
		OpponentBoard->OnColumnClicked.AddDynamic(this, &UDiceHUDWidget::HandleBoardColumnClicked);
	}

	// ---- 中缝：轮次 / 行动 / 阶段 ----
	UOverlay* Divider = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Divider"));
	if (RootBox)
	{
		if (UVerticalBoxSlot* PanelSlot14 = RootBox->AddChildToVerticalBox(Divider))
		{
			PanelSlot14->SetPadding(FMargin(0.f, 4.f, 0.f, 4.f));
			PanelSlot14->SetHorizontalAlignment(HAlign_Fill);
			PanelSlot14->SetVerticalAlignment(VAlign_Center);
		}
	}

	UVerticalBox* DividerBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DividerBox"));
	if (UOverlaySlot* PanelSlot15 = Divider->AddChildToOverlay(DividerBox))
	{
		PanelSlot15->SetHorizontalAlignment(HAlign_Fill);
		PanelSlot15->SetVerticalAlignment(VAlign_Center);
	}

	UHorizontalBox* RoundRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("RoundRow"));
	if (UVerticalBoxSlot* PanelSlot16 = DividerBox->AddChildToVerticalBox(RoundRow))
	{
		PanelSlot16->SetHorizontalAlignment(HAlign_Center);
	}

	RoundText = DiceUI::MakeText(WidgetTree, TEXT("RoundText"), FText::FromString(TEXT("第 1 / 9 轮")), Theme.HeaderFontSize, Theme.TextBright, true, true);
	PhaseText = DiceUI::MakeText(WidgetTree, TEXT("PhaseText"), FText::FromString(TEXT("阶段：掷骰")), Theme.HeaderFontSize, Theme.Gold, true, true);
	DiceHUDPrivate::AddRowChild(RoundRow, RoundText, FMargin(0.f, 0.f, 10.f, 0.f));
	DiceHUDPrivate::AddRowChild(RoundRow, PhaseText);

	TurnText = DiceUI::MakeText(WidgetTree, TEXT("TurnText"), FText::FromString(TEXT("行动：玩家")), Theme.LogFontSize, Theme.TextDim, false, true);
	if (UVerticalBoxSlot* PanelSlot17 = DividerBox->AddChildToVerticalBox(TurnText))
	{
		PanelSlot17->SetHorizontalAlignment(HAlign_Center);
		PanelSlot17->SetPadding(FMargin(0.f, 2.f, 0.f, 0.f));
	}

	EndActions = WidgetTree->ConstructWidget<UHorizontalBox>();
	DividerBox->AddChildToVerticalBox(EndActions)->SetHorizontalAlignment(HAlign_Center);
	for (bool bReplay : {true,false})
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>();
		Button->AddChild(DiceUI::MakeText(WidgetTree, NAME_None, FText::FromString(bReplay ? TEXT("再来一局") : TEXT("重新设置")), Theme.HeaderFontSize, Theme.TextInk, true, false));
		EndActions->AddChildToHorizontalBox(Button)->SetPadding(FMargin(4.f));
		if (bReplay) Button->OnClicked.AddDynamic(this, &UDiceHUDWidget::RematchClicked);
		else Button->OnClicked.AddDynamic(this, &UDiceHUDWidget::SetupClicked);
	}
	EndActions->SetVisibility(ESlateVisibility::Collapsed);

	// ---- 玩家棋盘（下，向下堆） ----
	PlayerBoard = CreateWidget<UDiceBoardWidget>(this, BoardClass ? BoardClass.Get() : UDiceBoardWidget::StaticClass());
	if (PlayerBoard && RootBox)
	{
		PlayerBoard->StackDirection = EDiceStackDirection::Down;
		PlayerBoard->PlayerIndex = 0;
		PlayerBoard->CellSize = Theme.CellSize;
		PlayerBoard->CellGap = Theme.CellGap;
		PlayerBoard->ColumnSpacing = Theme.ColumnSpacing;
		if (UVerticalBoxSlot* PanelSlot18 = RootBox->AddChildToVerticalBox(PlayerBoard))
		{
			PanelSlot18->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			PanelSlot18->SetHorizontalAlignment(HAlign_Center);
			PanelSlot18->SetVerticalAlignment(VAlign_Top);
		}
		PlayerBoard->OnColumnHover.AddUObject(this, &UDiceHUDWidget::HandleColumnHover);
		PlayerBoard->OnColumnClicked.AddDynamic(this, &UDiceHUDWidget::HandleBoardColumnClicked);
	}

	// ------------------------------------------------------------ 角色牌
	const TSubclassOf<UDiceCharacterPlateWidget> PlateWidgetResolved =
		PlateClass ? PlateClass : TSubclassOf<UDiceCharacterPlateWidget>(UDiceCharacterPlateWidget::StaticClass());

	PlayerPlate = CreateWidget<UDiceCharacterPlateWidget>(this, PlateWidgetResolved);
	if (PlayerPlate)
	{
		PlayerPlate->PlayerIndex = 0;
		PlayerPlate->bIsOpponent = false;
		PlayerPlate->SetCharacterName(PlayerName);
		DiceHUDPrivate::Place(Root, PlayerPlate, FAnchors(0.015f, 0.350f, 0.315f, 0.620f), FMargin(0.f), 2);
	}

	OpponentPlate = CreateWidget<UDiceCharacterPlateWidget>(this, PlateWidgetResolved);
	if (OpponentPlate)
	{
		OpponentPlate->PlayerIndex = 1;
		OpponentPlate->bIsOpponent = true;
		OpponentPlate->SetCharacterName(OpponentName);
		DiceHUDPrivate::Place(Root, OpponentPlate, FAnchors(0.685f, 0.350f, 0.985f, 0.620f), FMargin(0.f), 2);
	}

	// 取景画面与操作行分开；长骰池可水平滚动，不侵入棋盘。
	auto AddView = [&](int32 Side, const FAnchors& ViewBounds, const FAnchors& ControlsBounds,
		TObjectPtr<UDiceCameraPaneWidget>& Pane, TObjectPtr<UDicePoolWidget>& Pool)
	{
		Pane = CreateWidget<UDiceCameraPaneWidget>(this, PaneClass);
		if (Pane)
		{
			Pane->PlayerIndex = Side;
			Pane->bCreatePool = false;
			Pane->SetPaneTitle(FText::GetEmpty());
			Pane->SetVisibility(ESlateVisibility::HitTestInvisible);
			DiceHUDPrivate::Place(Root, Pane, ViewBounds, FMargin(0.f), 2);
		}

		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		DiceHUDPrivate::Place(Root, Row, ControlsBounds, FMargin(0.f), 2);
		UTextBlock* Label = DiceUI::MakeText(WidgetTree, NAME_None,
			FText::FromString(Side == 0 ? TEXT("我方视角") : TEXT("敌方视角")), Theme.LogFontSize, Theme.TextBright, true, true);
		DiceHUDPrivate::AddRowChild(Row, Label, FMargin(0.f, 0.f, 8.f, 0.f));
		Pool = CreateWidget<UDicePoolWidget>(this, PoolClass ? PoolClass.Get() : UDicePoolWidget::StaticClass());
		if (Pool)
		{
			Pool->OwnerIndex = Side;
			Pool->bCompact = true;
			Pool->DieSize = Theme.CellSize * 0.58f;
			Pool->OnDiePicked.AddDynamic(this, &UDiceHUDWidget::HandlePoolDiePicked);
			UScrollBox* Scroller = WidgetTree->ConstructWidget<UScrollBox>();
			Scroller->SetOrientation(Orient_Horizontal);
			Scroller->AddChild(Pool);
			DiceHUDPrivate::AddRowChild(Row, Scroller, FMargin(0.f), ESlateSizeRule::Fill);
		}
	};
	AddView(0, FAnchors(0.022f, 0.655f, 0.278f, 0.895f), FAnchors(0.022f, 0.902f, 0.31f, 0.99f), PlayerPane, PlayerPool);
	AddView(1, FAnchors(0.722f, 0.085f, 0.978f, 0.325f), FAnchors(0.69f, 0.002f, 0.978f, 0.082f), OpponentPane, OpponentPool);

	// ------------------------------------------------------------ 日志
	LogText = DiceUI::MakeText(WidgetTree, TEXT("LogText"), FText::FromString(TEXT("—— 日志 ——")), Theme.LogFontSize, Theme.TextDim, false, true);
	LogText->SetJustification(ETextJustify::Center);
	LogText->SetAutoWrapText(true);
	LogText->SetVisibility(ESlateVisibility::HitTestInvisible);
	DiceHUDPrivate::Place(Root, LogText, FAnchors(0.30f, 0.905f, 0.70f, 0.995f), FMargin(0.f), 2);

	// ------------------------------------------------------------ 中央大字提示
	CalloutBox = DiceUI::MakePanel(WidgetTree, TEXT("CalloutBox"),
		FLinearColor(0.04f, 0.035f, 0.045f, 0.82f), 10.f, 1.5f, FLinearColor(Theme.InkRed.R, Theme.InkRed.G, Theme.InkRed.B, 0.85f));
	if (CalloutBox)
	{
		CalloutBox->SetPadding(FMargin(28.f, 10.f, 28.f, 12.f));
		CalloutBox->SetHorizontalAlignment(HAlign_Center);
		CalloutBox->SetVerticalAlignment(VAlign_Center);
		CalloutBox->SetVisibility(ESlateVisibility::Collapsed);
		DiceHUDPrivate::Place(Root, CalloutBox, FAnchors(0.36f, 0.44f, 0.64f, 0.55f), FMargin(0.f), 5);

		CalloutText = DiceUI::MakeText(WidgetTree, TEXT("CalloutText"), FText::GetEmpty(), 34, Theme.TextBright, true, true);
		CalloutText->SetJustification(ETextJustify::Center);
		CalloutBox->SetContent(CalloutText);
	}
}

void UDiceHUDWidget::SetCameraTextures(UTextureRenderTarget2D* InPlayerRenderTarget, UTextureRenderTarget2D* InOpponentRenderTarget)
{
	if (PlayerPane)
	{
		PlayerPane->SetRenderTarget(InPlayerRenderTarget);
	}
	if (OpponentPane)
	{
		OpponentPane->SetRenderTarget(InOpponentRenderTarget);
	}
}

void UDiceHUDWidget::PlayRollReveal(int32 Side)
{
	if (PlayerPane && Side != 1)
	{
		PlayerPane->PlayRollReveal();
	}
	if (OpponentPane && Side != 0)
	{
		OpponentPane->PlayRollReveal();
	}
}

void UDiceHUDWidget::ResolvePools()
{
	if (!PlayerPool && PlayerPane)
	{
		PlayerPool = PlayerPane->GetPool();
		if (PlayerPool)
		{
			PlayerPool->OwnerIndex = 0;
			PlayerPool->OnDiePicked.AddDynamic(this, &UDiceHUDWidget::HandlePoolDiePicked);
		}
	}

	if (!OpponentPool && OpponentPane)
	{
		OpponentPool = OpponentPane->GetPool();
		if (OpponentPool)
		{
			OpponentPool->OwnerIndex = 1;
			OpponentPool->OnDiePicked.AddDynamic(this, &UDiceHUDWidget::HandlePoolDiePicked);
		}
	}
}

void UDiceHUDWidget::RefreshMatch(const FDiceMatchSnapshot& InSnapshot)
{
	// A changed phase alone can mean cancel or redraw. Confirm the old pending id actually landed.
	int32 PlacedColumn = INDEX_NONE, PlacedFace = 0;
	const int32 Actor = Snapshot.CurrentPicker;
	if (Snapshot.Phase == EDicePhase::Place && Snapshot.Pools.IsValidIndex(Actor) && InSnapshot.Boards.IsValidIndex(Actor))
	{
		const int32 Id = Snapshot.Pools[Actor].PendingDieId;
		for (int32 C = 0; C < InSnapshot.Boards[Actor].Columns.Num(); ++C)
			if (const auto* D = InSnapshot.Boards[Actor].Columns[C].Dice.FindByPredicate([Id](const FDiceRoll& Die){return Die.DieId == Id;})) { PlacedColumn = C; PlacedFace = D->Face; break; }
	}
	const int32 PreviousRound = LastRound;
	const TArray<FDiceBagState> PreviousBags = Snapshot.Bags;
	Snapshot = InSnapshot;

	if (InSnapshot.Bags.IsEmpty())
	{
		Snapshot.Bags = PreviousBags;
	}

	ResolvePools();
	RefreshBoards();
	if (PlacedColumn != INDEX_NONE && Snapshot.Boards.IsValidIndex(1-Actor) && Snapshot.Boards[1-Actor].IsValidColumn(PlacedColumn))
	{
		auto* Target = Actor == 0 ? OpponentBoard.Get() : PlayerBoard.Get();
		const auto& Col = Snapshot.Boards[1-Actor].Columns[PlacedColumn];
		if (Target && Target->ColumnWidgets.IsValidIndex(PlacedColumn)) for (int32 I=0; I<Col.Dice.Num(); ++I)
			if (Col.Dice[I].Face == PlacedFace)
				if (auto* Widget = Target->ColumnWidgets[PlacedColumn]->GetSlot(Col.RowAt(I))) Widget->FlashProtection();
	}

	if (PlayerPool)
	{
		const FDicePoolState Pool = Snapshot.Pools.IsValidIndex(0) ? Snapshot.Pools[0] : FDicePoolState();
		const bool bCanPick = (Snapshot.Phase == EDicePhase::Draft || Snapshot.Phase == EDicePhase::Place) && Snapshot.CurrentPicker == 0;
		PlayerPool->SetIsEnabled(bCanPick);
		PlayerPool->SetPoolState(Pool, bCanPick);
	}

	if (OpponentPool)
	{
		const FDicePoolState Pool = Snapshot.Pools.IsValidIndex(1) ? Snapshot.Pools[1] : FDicePoolState();
		const bool bCanPick = (Snapshot.Phase == EDicePhase::Draft || Snapshot.Phase == EDicePhase::Place) && Snapshot.CurrentPicker == 1;
		OpponentPool->SetIsEnabled(bCanPick);
		OpponentPool->SetPoolState(Pool, bCanPick);
	}

	if (PlayerPlate)
	{
		PlayerPlate->SetCharacterName(PlayerName);
		const int32 Score = Snapshot.Boards.IsValidIndex(0)
			? UDiceScoreLibrary::ScoreBoard(Snapshot.Boards[0], Snapshot.Rules.ScoreMode)
			: 0;
		PlayerPlate->SetScore(Score, PreviousRound != INDEX_NONE);
		PlayerPlate->SetBag(Snapshot.Bags.IsValidIndex(0) ? Snapshot.Bags[0] : FDiceBagState());
	}

	if (OpponentPlate)
	{
		OpponentPlate->SetCharacterName(OpponentName);
		const int32 Score = Snapshot.Boards.IsValidIndex(1)
			? UDiceScoreLibrary::ScoreBoard(Snapshot.Boards[1], Snapshot.Rules.ScoreMode)
			: 0;
		OpponentPlate->SetScore(Score, PreviousRound != INDEX_NONE);
		OpponentPlate->SetBag(Snapshot.Bags.IsValidIndex(1) ? Snapshot.Bags[1] : FDiceBagState());
	}

	RefreshTexts();
	ApplyTurnStates();
	RefreshPlacementPreview();

	// 新的一轮给一次中央提示（参考图那种大字）
	if (PreviousRound != INDEX_NONE && Snapshot.Round != PreviousRound)
	{
		PlayCallout(FText::FromString(FString::Printf(TEXT("第 %d 轮"), Snapshot.Round)));
	}

	LastRound = Snapshot.Round;

	OnMatchRefreshed();
}

void UDiceHUDWidget::ShowEndActions()
{
	if (EndActions) EndActions->SetVisibility(ESlateVisibility::Visible);
}

void UDiceHUDWidget::RefreshBoards()
{
	if (PlayerBoard && Snapshot.Boards.IsValidIndex(0))
	{
		PlayerBoard->ScoreMode = Snapshot.Rules.ScoreMode;
		PlayerBoard->SetBoardState(Snapshot.Boards[0], 0);
		UpdateBoardCellSize(PlayerBoard);
	}

	if (OpponentBoard && Snapshot.Boards.IsValidIndex(1))
	{
		OpponentBoard->ScoreMode = Snapshot.Rules.ScoreMode;
		OpponentBoard->SetBoardState(Snapshot.Boards[1], 1);
		UpdateBoardCellSize(OpponentBoard);
	}
}

void UDiceHUDWidget::UpdateBoardCellSize(UDiceBoardWidget* Board)
{
	if (!Board)
	{
		return;
	}

	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	// 1080p 设计高度下，一侧棋盘可用高度约 460px；列高越大格子越小，避免顶出画面
	constexpr float DesignHalfHeight = 460.f;
	const int32 MaxRows = FMath::Max(1, Board->GetMaxColumnHeight());
	const float Fit = (DesignHalfHeight / static_cast<float>(MaxRows)) - Theme.CellGap;
	const float Size = FMath::Clamp(FMath::Min(Theme.CellSize, Fit), 46.f, Theme.CellSize);

	Board->SetCellSize(Size);
}

void UDiceHUDWidget::RefreshTexts()
{
	if (RoundText)
	{
		// 对局没有轮次上限：只显示「第 N 轮」
		RoundText->SetText(FText::FromString(FString::Printf(TEXT("第 %d 轮"), Snapshot.Round)));
	}
	if (TurnText)
	{
		const FString PickerName = Snapshot.CurrentPicker == 0 ? PlayerName.ToString() : OpponentName.ToString();
		FString Instruction = PickerName;
		if (Snapshot.Phase == EDicePhase::Draft)
		{
			Instruction += TEXT(" · 点击己方骰池选骰");
		}
		else if (Snapshot.Phase == EDicePhase::Place)
		{
			Instruction += TEXT(" · 点击己方未满的列放置");
		}
		TurnText->SetText(FText::FromString(Instruction));
	}
	if (PhaseText)
	{
		PhaseText->SetText(FText::FromString(FString::Printf(TEXT("阶段：%s"), *UDiceScoreLibrary::GetPhaseLabel(Snapshot.Phase).ToString())));
		PhaseText->SetColorAndOpacity(FSlateColor(Snapshot.Phase == EDicePhase::Place ? DiceUI::Theme().Gold : DiceUI::Theme().TextBright));
	}
	if (ScoreStripText)
	{
		const bool bHasPlayer = Snapshot.Boards.IsValidIndex(0);
		const bool bHasOpponent = Snapshot.Boards.IsValidIndex(1);

		const FString PlayerColumns = bHasPlayer
			? UDiceScoreLibrary::MakeShapeLabel(UDiceScoreLibrary::ScoreColumnBreakdown(Snapshot.Boards[0], Snapshot.Rules.ScoreMode))
			: FString(TEXT("-"));
		const FString OpponentColumns = bHasOpponent
			? UDiceScoreLibrary::MakeShapeLabel(UDiceScoreLibrary::ScoreColumnBreakdown(Snapshot.Boards[1], Snapshot.Rules.ScoreMode))
			: FString(TEXT("-"));

		ScoreStripText->SetText(FText::FromString(FString::Printf(
			TEXT("对手列分 %s　‖　玩家列分 %s"), *OpponentColumns, *PlayerColumns)));
	}
	if (LogText)
	{
		const int32 Start = FMath::Max(0, Snapshot.Log.Num() - FMath::Max(1, MaxLogLines));
		TArray<FString> Lines;
		Lines.Reserve(Snapshot.Log.Num() - Start);
		for (int32 Index = Start; Index < Snapshot.Log.Num(); ++Index)
		{
			Lines.Add(Snapshot.Log[Index].ToString());
		}
		LogText->SetText(FText::FromString(FString::Join(Lines, TEXT("\n"))));
	}
}

void UDiceHUDWidget::HandleColumnHover(int32 Side, int32 Column, bool bEnter)
{
	if (!bEnter && (Side != HoverSide || Column != HoverColumn)) return;
	HoverSide = bEnter ? Side : INDEX_NONE;
	HoverColumn = bEnter ? Column : INDEX_NONE;
	RefreshPlacementPreview();
}

void UDiceHUDWidget::ApplyMarks(TMap<FIntVector,EDicePreviewState>&& Next)
{
	for (const auto& P : ActiveMarks)
		if (!Next.Contains(P.Key)) PreviewPlacement(P.Key.X, P.Key.Y, EDicePreviewState::None, P.Key.Z);
	for (const auto& P : Next)
		if (ActiveMarks.FindRef(P.Key) != P.Value) PreviewPlacement(P.Key.X, P.Key.Y, P.Value, P.Key.Z);
	ActiveMarks = MoveTemp(Next);
}

void UDiceHUDWidget::RefreshPlacementPreview()
{
	TMap<FIntVector,EDicePreviewState> Next;
	const int32 Side = Snapshot.CurrentPicker;
	if (Snapshot.Phase != EDicePhase::Place || !Snapshot.Boards.IsValidIndex(Side) || !Snapshot.Boards.IsValidIndex(1-Side) || !Snapshot.Pools.IsValidIndex(Side)) { ApplyMarks({}); return; }
	const auto& Pool = Snapshot.Pools[Side];
	const auto* Die = Pool.FindDie(Pool.PendingDieId);
	if (!Die) { ApplyMarks({}); return; }
	const auto& Own = Snapshot.Boards[Side];
	const bool Free = Snapshot.Rules.bFreePlacement || Snapshot.Rules.HasRole(Side,TEXT("cat"));
	const auto* Board = Side == 0 ? PlayerBoard.Get() : OpponentBoard.Get();
	const int32 Row = Board && HoverSide == Side && Board->ColumnWidgets.IsValidIndex(HoverColumn) ? Board->ColumnWidgets[HoverColumn]->HoveredRow : INDEX_NONE;
	const bool Focus = Free && Row != INDEX_NONE && UDiceScoreLibrary::IsLegalPlacement(Own, HoverColumn, Row, true);
	for (int32 C = 0; C < Own.Columns.Num(); ++C)
		for (int32 R = 0; R < Own.Columns[C].Height; ++R)
			if ((!Focus || (C == HoverColumn && R == Row)) && UDiceScoreLibrary::IsLegalPlacement(Own,C,R,Free)) Next.Add({Side,C,R},EDicePreviewState::Legal);
	if (HoverSide == Side && (!Free || Focus))
	{
		const auto& Opp = Snapshot.Boards[1-Side];
		const auto FX = UDiceScoreLibrary::EvaluatePlacement(Own,Opp,HoverColumn,*Die,Snapshot.Rules,Free ? Row : INDEX_NONE);
		if (FX.LandingRow != INDEX_NONE)
		{
			if (Opp.IsValidColumn(HoverColumn)) for (int32 I=0; I<Opp.Columns[HoverColumn].Dice.Num(); ++I)
			{
				const auto& Col = Opp.Columns[HoverColumn];
				if (Col.Dice[I].Face == Die->Face) Next.Add({1-Side,HoverColumn,Col.RowAt(I)}, FX.DestroyedRows.Contains(I) ? EDicePreviewState::Doomed : EDicePreviewState::Immune);
			}
			if (TurnText) TurnText->SetText(FText::FromString(FString::Printf(TEXT("第 %d 列 · 第 %d 格　己方 %+d，对方 %+d"),HoverColumn+1,FX.LandingRow+1,FX.OwnDelta,FX.OpponentDelta)));
			ApplyMarks(MoveTemp(Next)); return;
		}
	}
	if (TurnText) TurnText->SetText(FText::FromString(Free ? TEXT("选择己方空格") : TEXT("选择己方未满的列")));
	ApplyMarks(MoveTemp(Next));
}

void UDiceHUDWidget::ApplyTurnStates()
{
	const bool bPlayerActive = Snapshot.CurrentPicker == 0;

	if (PlayerPlate)
	{
		PlayerPlate->SetActive(bPlayerActive);
	}
	if (OpponentPlate)
	{
		OpponentPlate->SetActive(!bPlayerActive);
	}
	if (PlayerPane)
	{
		PlayerPane->SetActive(bPlayerActive);
	}
	if (OpponentPane)
	{
		OpponentPane->SetActive(!bPlayerActive);
	}
}

void UDiceHUDWidget::PlayCallout(const FText& Text, const float HoldSeconds)
{
	if (!CalloutBox)
	{
		return;
	}

	CalloutText->SetText(Text);
	CalloutBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	CalloutBox->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	if (Animator && CalloutHandle != INDEX_NONE)
	{
		Animator->Stop(CalloutHandle);
	}

	TWeakObjectPtr<UBorder> WeakBox(CalloutBox);

	DiceUI::Play(Animator, 0.24f, EDiceEase::OutBack,
		[WeakBox](const float Alpha)
		{
			if (UBorder* Box = WeakBox.Get())
			{
				const float Scale = FMath::Lerp(0.82f, 1.f, Alpha);
				Box->SetRenderScale(FVector2D(Scale, Scale));
				Box->SetRenderOpacity(Alpha);
			}
		});

	CalloutHandle = DiceUI::Play(Animator, 0.30f, EDiceEase::InCubic,
		[WeakBox](const float Alpha)
		{
			if (UBorder* Box = WeakBox.Get())
			{
				Box->SetRenderOpacity(1.f - Alpha);
			}
		},
		[WeakBox]()
		{
			if (UBorder* Box = WeakBox.Get())
			{
				Box->SetVisibility(ESlateVisibility::Collapsed);
				Box->SetRenderScale(FVector2D(1.f, 1.f));
				Box->SetRenderOpacity(1.f);
			}
		},
		FMath::Max(0.f, HoldSeconds));
}

void UDiceHUDWidget::AddLogLine(const FText& Line)
{
	Snapshot.Log.Add(Line);
	RefreshTexts();
}

void UDiceHUDWidget::PreviewPlacement(const int32 PlayerIndex, const int32 ColumnIndex, const EDicePreviewState State, const int32 Row)
{
	if (PlayerIndex == 0)
	{
		if (PlayerBoard)
		{
			PlayerBoard->PreviewColumn(ColumnIndex, State, Row);
		}
	}
	else if (OpponentBoard)
	{
		OpponentBoard->PreviewColumn(ColumnIndex, State, Row);
	}
}

void UDiceHUDWidget::ClearPreviews()
{
	ActiveMarks.Reset();
	if (PlayerBoard)
	{
		PlayerBoard->ClearPreviews();
	}
	if (OpponentBoard)
	{
		OpponentBoard->ClearPreviews();
	}
}

void UDiceHUDWidget::HandleBoardColumnClicked(const int32 PlayerIndex, const int32 ColumnIndex)
{
	OnColumnClicked.Broadcast(PlayerIndex, ColumnIndex);
}

void UDiceHUDWidget::HandlePoolDiePicked(const int32 PoolOwnerIndex, const int32 PoolIndex, const int32 DieId)
{
	OnDiePicked.Broadcast(PoolOwnerIndex, PoolIndex, DieId);
}

void UDiceHUDWidget::LoadDemoMatch()
{
	FDiceMatchSnapshot Demo;
	Demo.Round = 3;
	Demo.MaxRounds = 9;
	Demo.Phase = EDicePhase::Draft;
	Demo.CurrentPicker = 0;
	Demo.Rules.ScoreMode = EDiceScoreMode::Standard;

	// 玩家：标准 [3,3,3]，GDD 4.4 示例 6,6,2 / 10,10,10 / 4,4,7 = 139
	FDiceBoardState PlayerBoardState = UDiceScoreLibrary::MakeBoard({ 3, 3, 3 });
	PlayerBoardState.Columns[0].Dice = {
		FDiceRoll(EDiceType::D6, 6, 0, 1), FDiceRoll(EDiceType::D6, 6, 0, 2), FDiceRoll(EDiceType::D8, 2, 0, 3) };
	PlayerBoardState.Columns[1].Dice = {
		FDiceRoll(EDiceType::D10, 10, 0, 4), FDiceRoll(EDiceType::D10, 10, 0, 5), FDiceRoll(EDiceType::D10, 10, 0, 6) };
	PlayerBoardState.Columns[2].Dice = {
		FDiceRoll(EDiceType::D10, 4, 0, 7), FDiceRoll(EDiceType::D10, 4, 0, 8), FDiceRoll(EDiceType::D8, 7, 0, 9) };

	// 对手：异形 [4,3,2]，第 1 列底部免疫
	FDiceBoardState OpponentBoardState = UDiceScoreLibrary::MakeBoard({ 4, 3, 2 });
	FDiceRoll ImmuneDie(EDiceType::D8, 8, 1, 10);
	ImmuneDie.bBottomImmune = true;
	OpponentBoardState.Columns[0].Dice = {
		ImmuneDie, FDiceRoll(EDiceType::D8, 5, 1, 11), FDiceRoll(EDiceType::D6, 3, 1, 12) };
	OpponentBoardState.Columns[1].Dice = {
		FDiceRoll(EDiceType::D6, 5, 1, 13), FDiceRoll(EDiceType::D10, 10, 1, 14) };
	OpponentBoardState.Columns[2].Dice = {
		FDiceRoll(EDiceType::D8, 2, 1, 15) };

	Demo.Boards.Add(PlayerBoardState);
	Demo.Boards.Add(OpponentBoardState);

	// 双方各自骰池（GDD 20.2 第 3 轮）
	FDicePoolState P1Pool;
	P1Pool.OwnerIndex = 0;
	P1Pool.Dice = { FDiceRoll(EDiceType::D8, 7, 0, 16), FDiceRoll(EDiceType::D6, 5, 0, 17) };

	FDicePoolState P2Pool;
	P2Pool.OwnerIndex = 1;
	P2Pool.Dice = { FDiceRoll(EDiceType::D10, 3, 1, 18), FDiceRoll(EDiceType::D8, 2, 1, 19) };

	Demo.Pools.Add(P1Pool);
	Demo.Pools.Add(P2Pool);

	// 骰袋（角色牌下方的「携带骰子」列表）
	FDiceBagState P1Bag;
	P1Bag.Add(EDiceType::D6, 3);
	P1Bag.Add(EDiceType::D6, 4);
	P1Bag.Add(EDiceType::D8, 2);
	P1Bag.Add(EDiceType::D10, 1);

	FDiceBagState P2Bag;
	P2Bag.Add(EDiceType::D6, 2);
	P2Bag.Add(EDiceType::D6, 3);
	P2Bag.Add(EDiceType::D8, 3);
	P2Bag.Add(EDiceType::D10, 2);

	Demo.Bags.Add(P1Bag);
	Demo.Bags.Add(P2Bag);

	Demo.Log = {
		FText::FromString(TEXT("第 3 轮 · 先选 P1")),
		FText::FromString(TEXT("P1 骰池：D8·7 / D6·5")),
		FText::FromString(TEXT("P2 骰池：D10·3 / D8·2")),
		FText::FromString(TEXT("点己方骰子，再点己方列落子并换手"))
	};

	LastRound = INDEX_NONE;
	RefreshMatch(Demo);
}
