// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceBoardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "DiceMiniGame/Libraries/DiceScoreLibrary.h"
#include "DiceMiniGame/UI/DiceColumnWidget.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "DiceUIThemeUtils.h"

void UDiceBoardWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!Animator)
	{
		Animator = NewObject<UDiceUIAnimator>(this, TEXT("BoardAnimator"));
	}
}

TSharedRef<SWidget> UDiceBoardWidget::RebuildWidget()
{
	if (WidgetTree && DiceUI::IsTreeEmpty(WidgetTree))
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UDiceBoardWidget::BuildDefaultLayout()
{
	UHorizontalBox* Root = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("BoardRoot"));
	WidgetTree->RootWidget = Root;
	ColumnContainer = Root;
}

void UDiceBoardWidget::SetCellSize(const float InCellSize)
{
	CellSize = FMath::Max(8.f, InCellSize);
	for (UDiceColumnWidget* Column : ColumnWidgets)
	{
		if (Column)
		{
			Column->CellSize = CellSize;
			Column->CellGap = CellGap;
			Column->ApplyCellSize();
		}
	}
}

int32 UDiceBoardWidget::GetMaxColumnHeight() const
{
	int32 MaxHeight = 1;
	for (const FDiceColumnState& Column : BoardState.Columns)
	{
		MaxHeight = FMath::Max(MaxHeight, Column.Height);
	}
	return MaxHeight;
}

void UDiceBoardWidget::EnsureColumns(const int32 ColumnCount)
{
	UPanelWidget* Container = ColumnContainer
		? ColumnContainer.Get()
		: (WidgetTree ? Cast<UPanelWidget>(WidgetTree->RootWidget) : nullptr);
	if (!Container)
	{
		return;
	}

	// 形状可能变化，多余的列先移除
	while (ColumnWidgets.Num() > ColumnCount)
	{
		if (UDiceColumnWidget* Extra = ColumnWidgets.Pop())
		{
			Extra->RemoveFromParent();
		}
	}

	UClass* ColumnClass = ColumnWidgetClass ? ColumnWidgetClass.Get() : UDiceColumnWidget::StaticClass();

	while (ColumnWidgets.Num() < ColumnCount)
	{
		UDiceColumnWidget* Column = CreateWidget<UDiceColumnWidget>(this, ColumnClass);
		if (!Column)
		{
			break;
		}

		Column->StackDirection = StackDirection;
		Column->ScoreMode = ScoreMode;
		Column->DieWidgetClass = DieWidgetClass;
		Column->SetVisibility(ESlateVisibility::Visible);
		Column->CellSize = CellSize;
		Column->CellGap = CellGap;
		ColumnWidgets.Add(Column);

		if (UHorizontalBox* Box = Cast<UHorizontalBox>(Container))
		{
			if (UHorizontalBoxSlot* ColumnSlot = Box->AddChildToHorizontalBox(Column))
			{
				// 向上堆：列底对齐（贴着石板中缝）；向下堆：列顶对齐
				ColumnSlot->SetVerticalAlignment(StackDirection == EDiceStackDirection::Up ? VAlign_Bottom : VAlign_Top);
				ColumnSlot->SetHorizontalAlignment(HAlign_Center);
				ColumnSlot->SetPadding(FMargin(ColumnSpacing * 0.5f, 0.f, ColumnSpacing * 0.5f, 0.f));
			}
		}
		else
		{
			Container->AddChild(Column);
		}

		Column->OnHoverChanged.AddWeakLambda(this, [this](int32 Index, bool bEnter)
		{
			OnColumnHover.Broadcast(PlayerIndex, Index, bEnter);
		});
		Column->OnColumnClicked.AddDynamic(this, &UDiceBoardWidget::HandleColumnClicked);
	}
}

void UDiceBoardWidget::SetBoardState(const FDiceBoardState& InBoard, const int32 InPlayerIndex)
{
	PlayerIndex = InPlayerIndex;

	const int32 PreviousTotal = TotalScore;
	BoardState = InBoard;

	EnsureColumns(BoardState.Columns.Num());

	for (int32 Index = 0; Index < BoardState.Columns.Num(); ++Index)
	{
		if (!ColumnWidgets.IsValidIndex(Index) || !ColumnWidgets[Index])
		{
			continue;
		}
		ColumnWidgets[Index]->StackDirection = StackDirection;
		ColumnWidgets[Index]->CellSize = CellSize;
		ColumnWidgets[Index]->CellGap = CellGap;
		ColumnWidgets[Index]->SetColumnState(BoardState.Columns[Index], Index, ScoreMode);
	}

	RefreshSummary();

	if (TotalScore != PreviousTotal)
	{
		PlayScorePunch();
	}

	OnBoardRefreshed();
}

void UDiceBoardWidget::RefreshSummary()
{
	TotalScore = UDiceScoreLibrary::ScoreBoard(BoardState, ScoreMode);

	if (TotalScoreText)
	{
		TotalScoreText->SetText(FText::AsNumber(TotalScore));
		TotalScoreText->SetColorAndOpacity(FSlateColor(DiceUI::Theme().TextBright));
	}
}

void UDiceBoardWidget::PreviewColumn(const int32 ColumnIndex, const EDicePreviewState State, const int32 Row)
{
	if (ColumnWidgets.IsValidIndex(ColumnIndex) && ColumnWidgets[ColumnIndex])
	{
		ColumnWidgets[ColumnIndex]->SetPreview(Row, State);
	}
}

void UDiceBoardWidget::ClearPreviews()
{
	for (UDiceColumnWidget* Column : ColumnWidgets)
	{
		if (Column)
		{
			Column->ClearPreviews();
		}
	}
}

void UDiceBoardWidget::SetPlayerTitle(const FText& InTitle)
{
	if (PlayerTitleText)
	{
		PlayerTitleText->SetText(InTitle);
	}
}

void UDiceBoardWidget::HandleColumnClicked(const int32 InColumnIndex)
{
	OnColumnClicked.Broadcast(PlayerIndex, InColumnIndex);
}

void UDiceBoardWidget::PlayScorePunch()
{
	if (!TotalScoreText)
	{
		return;
	}

	TWeakObjectPtr<UTextBlock> WeakText(TotalScoreText);
	TotalScoreText->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	DiceUI::Play(Animator, 0.32f, EDiceEase::OutBack,
		[WeakText](const float Alpha)
		{
			if (UTextBlock* Text = WeakText.Get())
			{
				const float Scale = FMath::Lerp(1.4f, 1.f, Alpha);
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
