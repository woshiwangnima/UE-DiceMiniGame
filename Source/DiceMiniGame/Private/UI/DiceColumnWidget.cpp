// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceColumnWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Widget.h"
#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"
#include "DiceMiniGame/UI/DiceDieWidget.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "DiceUIThemeUtils.h"

void UDiceColumnWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!Animator)
	{
		Animator = NewObject<UDiceUIAnimator>(this, TEXT("ColumnAnimator"));
	}
}

TSharedRef<SWidget> UDiceColumnWidget::RebuildWidget()
{
	if (WidgetTree && DiceUI::IsTreeEmpty(WidgetTree))
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UDiceColumnWidget::BuildDefaultLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ColumnRoot"));
	WidgetTree->RootWidget = Root;

	DieContainer = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DieContainer"));

	ScoreText = DiceUI::MakeText(WidgetTree, TEXT("ScoreText"), FText::FromString(TEXT("0")),
		Theme.ColumnScoreFontSize, Theme.TextBright, true, true);
	if (ScoreText)
	{
		ScoreText->SetJustification(ETextJustify::Center);
		ScoreText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	const bool bStackUp = (StackDirection == EDiceStackDirection::Up);
	const float ScorePaddingTop = bStackUp ? 10.f : 0.f;
	const float ScorePaddingBottom = bStackUp ? 0.f : 10.f;

	// 分数永远贴在「靠中心」的一侧
	if (!bStackUp && ScoreText)
	{
		if (UVerticalBoxSlot* BoxSlot = Root->AddChildToVerticalBox(ScoreText))
		{
			BoxSlot->SetPadding(FMargin(0.f, ScorePaddingTop, 0.f, ScorePaddingBottom));
			BoxSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}

	if (DieContainer)
	{
		if (UVerticalBoxSlot* BoxSlot = Root->AddChildToVerticalBox(DieContainer))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}

	if (bStackUp && ScoreText)
	{
		if (UVerticalBoxSlot* BoxSlot = Root->AddChildToVerticalBox(ScoreText))
		{
			BoxSlot->SetPadding(FMargin(0.f, ScorePaddingTop, 0.f, ScorePaddingBottom));
			BoxSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}
}

UPanelWidget* UDiceColumnWidget::GetOrCreateContainer() const
{
	if (DieContainer)
	{
		return DieContainer;
	}
	return WidgetTree ? Cast<UPanelWidget>(WidgetTree->RootWidget) : nullptr;
}

void UDiceColumnWidget::EnsureSlots()
{
	UPanelWidget* Container = GetOrCreateContainer();
	if (!Container)
	{
		return;
	}

	if (SlotWidgets.Num() != ColumnHeight)
	{
		SlotWidgets.SetNum(ColumnHeight);
	}

	UClass* DieClass = DieWidgetClass ? DieWidgetClass.Get() : UDiceDieWidget::StaticClass();

	// 上方（对手）棋盘：第 1 行在视觉最下方，所以从高行往低行添加
	const bool bReverse = (StackDirection == EDiceStackDirection::Up);

	for (int32 Iteration = 0; Iteration < ColumnHeight; ++Iteration)
	{
		const int32 Row = bReverse ? (ColumnHeight - 1 - Iteration) : Iteration;

		if (SlotWidgets.IsValidIndex(Row) && SlotWidgets[Row])
		{
			continue;
		}

		UDiceDieWidget* DieWidget = CreateWidget<UDiceDieWidget>(this, DieClass);
		if (!DieWidget)
		{
			continue;
		}

		// 棋盘格只是显示，整列统一接收放置点击。
		DieWidget->SetVisibility(ESlateVisibility::HitTestInvisible);

		// 固定尺寸，避免蓝图设计器里没有内容时塌成 0
		UWidget* ChildToAdd = DieWidget;
		if (USizeBox* Cell = WidgetTree ? WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()) : nullptr)
		{
			Cell->SetWidthOverride(CellSize);
			Cell->SetHeightOverride(CellSize);
			Cell->AddChild(DieWidget);
			ChildToAdd = Cell;
		}

		if (UVerticalBox* Box = Cast<UVerticalBox>(Container))
		{
			if (UVerticalBoxSlot* BoxSlot = Box->AddChildToVerticalBox(ChildToAdd))
			{
				BoxSlot->SetPadding(FMargin(0.f, CellGap * 0.5f, 0.f, CellGap * 0.5f));
				BoxSlot->SetHorizontalAlignment(HAlign_Center);
			}
		}
		else
		{
			Container->AddChild(ChildToAdd);
		}

		SlotWidgets[Row] = DieWidget;
	}
}

void UDiceColumnWidget::SetColumnState(const FDiceColumnState& InColumn, const int32 InColumnIndex, const EDiceScoreMode InScoreMode)
{
	ColumnIndex = InColumnIndex;
	ColumnHeight = FMath::Max(1, InColumn.Height);
	ScoreMode = InScoreMode;

	EnsureSlots();

	for (int32 Row = 0; Row < ColumnHeight; ++Row)
	{
		UDiceDieWidget* DieWidget = SlotWidgets.IsValidIndex(Row) ? SlotWidgets[Row] : nullptr;
		if (!DieWidget)
		{
			continue;
		}

		const int32 Index = InColumn.IndexAtRow(Row);
		if (Index != INDEX_NONE)
		{
			const FDiceRoll& Die = InColumn.Dice[Index];
			const bool bChanged = DieWidget->bEmptySlot || DieWidget->Face != Die.Face || DieWidget->DiceType != Die.Type;
			if (bChanged || DieWidget->bBottomImmune != Die.bBottomImmune || DieWidget->bLocked != Die.bIndestructible || DieWidget->bAnchored != Die.bImmovable)
			{
				DieWidget->bLocked = Die.bIndestructible;
				DieWidget->bAnchored = Die.bImmovable;
				DieWidget->SetDie(Die.Type, Die.Face, Die.bBottomImmune, bChanged);
			}
		}
		else
		{
			if (!DieWidget->bEmptySlot) DieWidget->ClearDie(true);
		}
	}

	ApplyCellSize();

	const int32 NewScore = UDiceScoreLibrary::ScoreColumn(InColumn.Dice, ScoreMode);
	const bool bScoreChanged = (NewScore != ColumnScore);
	if (bScoreChanged && GetWorld())
	{
		VisibleDelta = NewScore - ColumnScore;
		GetWorld()->GetTimerManager().SetTimer(DeltaTimeout, FTimerDelegate::CreateWeakLambda(this,[this](){ VisibleDelta = 0; RefreshTexts(); }), 0.85f, false);
	}
	ColumnScore = NewScore;

	RefreshTexts();

	if (bScoreChanged && ColumnScore > 0)
	{
		PlayScorePop();
	}

	OnColumnRefreshed();
}

void UDiceColumnWidget::SetPreview(const int32 Row, const EDicePreviewState State)
{
	if (Row < 0)
	{
		for (UDiceDieWidget* DieWidget : SlotWidgets)
		{
			if (DieWidget)
			{
				DieWidget->SetPreviewState(State);
			}
		}
		return;
	}

	if (SlotWidgets.IsValidIndex(Row) && SlotWidgets[Row])
	{
		SlotWidgets[Row]->SetPreviewState(State);
	}
}

void UDiceColumnWidget::ClearPreviews()
{
	for (UDiceDieWidget* DieWidget : SlotWidgets)
	{
		if (DieWidget)
		{
			DieWidget->SetPreviewState(EDicePreviewState::None);
		}
	}
}

void UDiceColumnWidget::NotifyClicked()
{
	OnColumnClicked.Broadcast(ColumnIndex);
}

UDiceDieWidget* UDiceColumnWidget::GetSlot(const int32 Row) const
{
	return SlotWidgets.IsValidIndex(Row) ? SlotWidgets[Row] : nullptr;
}

void UDiceColumnWidget::ApplyCellSize()
{
	for (UDiceDieWidget* DieWidget : SlotWidgets)
	{
		if (!DieWidget)
		{
			continue;
		}

		if (USizeBox* Cell = Cast<USizeBox>(DieWidget->GetParent()))
		{
			Cell->SetWidthOverride(CellSize);
			Cell->SetHeightOverride(CellSize);
		}
	}
}

void UDiceColumnWidget::RefreshTexts()
{
	if (ScoreText)
	{
		ScoreText->SetText(VisibleDelta ? FText::FromString(FString::Printf(TEXT("%d (%+d)"),ColumnScore,VisibleDelta)) : ColumnScore > 0 ? FText::AsNumber(ColumnScore) : FText::GetEmpty());
		ScoreText->SetColorAndOpacity(FSlateColor(ColumnScore > 0 ? DiceUI::Theme().TextBright : DiceUI::Theme().TextDim));
	}
	if (ColumnTitleText)
	{
		ColumnTitleText->SetText(FText::FromString(FString::Printf(TEXT("列%d"), ColumnIndex + 1)));
	}
}

void UDiceColumnWidget::PlayScorePop()
{
	if (!ScoreText)
	{
		return;
	}

	TWeakObjectPtr<UTextBlock> WeakText(ScoreText);
	ScoreText->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	DiceUI::Play(Animator, 0.26f, EDiceEase::OutBack,
		[WeakText](const float Alpha)
		{
			if (UTextBlock* Text = WeakText.Get())
			{
				const float Scale = FMath::Lerp(1.35f, 1.f, Alpha);
				Text->SetRenderScale(FVector2D(Scale, Scale));
			}
		},
		[WeakText]()
		{
			if (UTextBlock* Text = WeakText.Get())
			{
				Text->SetRenderScale(FVector2D(1.f, 1.f));
			}
		});
}

void UDiceColumnWidget::NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Super::NativeOnMouseEnter(Geometry, Event);
	HoveredRow = RowUnderPointer(Event.GetScreenSpacePosition());
	OnHoverChanged.Broadcast(ColumnIndex, true);
}

void UDiceColumnWidget::NativeOnMouseLeave(const FPointerEvent& Event)
{
	Super::NativeOnMouseLeave(Event);
	HoveredRow = INDEX_NONE;
	OnHoverChanged.Broadcast(ColumnIndex, false);
}

int32 UDiceColumnWidget::RowUnderPointer(FVector2D Position) const
{
	for (int32 R = 0; R < SlotWidgets.Num(); ++R)
		if (SlotWidgets[R] && SlotWidgets[R]->GetCachedGeometry().IsUnderLocation(Position)) return R;
	return INDEX_NONE;
}

FReply UDiceColumnWidget::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const int32 Row = RowUnderPointer(Event.GetScreenSpacePosition());
	if (Row != HoveredRow) { HoveredRow = Row; OnHoverChanged.Broadcast(ColumnIndex, true); }
	return Super::NativeOnMouseMove(Geometry, Event);
}

FReply UDiceColumnWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		ClickedRow = RowUnderPointer(InMouseEvent.GetScreenSpacePosition());
		NotifyClicked();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
