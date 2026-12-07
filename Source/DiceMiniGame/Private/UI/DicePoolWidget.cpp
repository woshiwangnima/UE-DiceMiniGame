// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DicePoolWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "DiceMiniGame/UI/DiceDieWidget.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "DiceUIThemeUtils.h"

void UDicePoolWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!Animator)
	{
		Animator = NewObject<UDiceUIAnimator>(this, TEXT("PoolAnimator"));
	}
}

TSharedRef<SWidget> UDicePoolWidget::RebuildWidget()
{
	if (WidgetTree && DiceUI::IsTreeEmpty(WidgetTree))
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UDicePoolWidget::BuildDefaultLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();
	const bool bUseFrame = bShowFrame && !bCompact;

	UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PoolRoot"));
	if (!Root)
	{
		return;
	}

	if (bUseFrame)
	{
		PoolFrame = DiceUI::MakeMaterialPanel(WidgetTree, TEXT("PoolFrame"), Theme.PanelMaterial, PoolFrameMID,
			FLinearColor(0.075f, 0.065f, 0.075f, 0.82f), 12.f);
		PoolFrame->SetPadding(bCompact ? FMargin(0.f) : FMargin(16.f, 10.f, 16.f, 12.f));
		PoolFrame->SetContent(Root);
		WidgetTree->RootWidget = PoolFrame;
	}
	else
	{
		// 紧凑模式：没有底板，根就是这一行骰子（内嵌到机位窗覆层里用）
		WidgetTree->RootWidget = Root;
	}

	if (bShowTitle && !bCompact)
	{
		PoolTitleText = DiceUI::MakeText(WidgetTree, TEXT("PoolTitleText"),
			PoolTitle.IsEmpty() ? FText::FromString(TEXT("骰池")) : PoolTitle,
			Theme.HeaderFontSize, Theme.TextDim, true, true);
		if (UVerticalBoxSlot* TitleSlot = Root->AddChildToVerticalBox(PoolTitleText))
		{
			TitleSlot->SetHorizontalAlignment(HAlign_Center);
			TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
		}
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("DieContainer"));
	if (UVerticalBoxSlot* RowSlot = Root->AddChildToVerticalBox(Row))
	{
		RowSlot->SetHorizontalAlignment(bCompact ? HAlign_Left : HAlign_Center);
	}
	DieContainer = Row;

	if (!bCompact)
	{
		PoolHintText = DiceUI::MakeText(WidgetTree, TEXT("PoolHintText"), FText::GetEmpty(), Theme.LogFontSize, Theme.Gold, false, true);
		PoolHintText->SetVisibility(ESlateVisibility::Collapsed);
		if (UVerticalBoxSlot* HintSlot = Root->AddChildToVerticalBox(PoolHintText))
		{
			HintSlot->SetHorizontalAlignment(HAlign_Center);
			HintSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
		}
	}

	ApplyFrameStyle();
}

void UDicePoolWidget::SetPoolState(const FDicePoolState& InPool, const bool bInActive)
{
	const bool bActiveChanged = bIsActive != bInActive;
	const bool bOwnerChanged = PoolState.OwnerIndex != InPool.OwnerIndex;
	const bool bSelectionChanged = PoolState.PendingDieId != InPool.PendingDieId;
	bool bDiceChanged = DieWidgets.Num() != InPool.Dice.Num() || PoolState.Dice.Num() != InPool.Dice.Num();
	for (int32 I = 0; !bDiceChanged && I < InPool.Dice.Num(); ++I)
	{
		const auto& A = PoolState.Dice[I]; const auto& B = InPool.Dice[I];
		bDiceChanged = A.DieId != B.DieId || A.Type != B.Type || A.Face != B.Face || A.bBottomImmune != B.bBottomImmune;
	}
	if (!bDiceChanged && !bOwnerChanged && !bSelectionChanged && !bActiveChanged) return;
	PoolState = InPool;
	bIsActive = bInActive;

	if (bDiceChanged) RebuildDieWidgets();
	else if (bSelectionChanged) SetPendingDie(InPool.PendingDieId);
	if (bOwnerChanged || bActiveChanged || !bSelectionChanged || bDiceChanged) RefreshTexts();
	if (bActiveChanged) ApplyFrameStyle();
	OnPoolRefreshed();
}

void UDicePoolWidget::ClearPool()
{
	PoolState.Dice.Reset();
	PoolState.PendingDieId = INDEX_NONE;
	RebuildDieWidgets();
	RefreshTexts();
	OnPoolRefreshed();
}

void UDicePoolWidget::RebuildDieWidgets()
{
	if (!DieContainer)
	{
		return;
	}

	UClass* DieClass = DieWidgetClass ? DieWidgetClass.Get() : UDiceDieWidget::StaticClass();
	const int32 NumDice = PoolState.Dice.Num();

	// 多出来的回收
	while (DieWidgets.Num() > NumDice)
	{
		if (UDiceDieWidget* Extra = DieWidgets.Pop())
		{
			DieContainer->RemoveChild(Extra->GetParent());
		}
	}

	while (DieWidgets.Num() < NumDice)
	{
		UDiceDieWidget* DieWidget = CreateWidget<UDiceDieWidget>(this, DieClass);
		if (!DieWidget)
		{
			break;
		}

		DieWidget->bClickable = true;
		DieWidget->SetVisibility(ESlateVisibility::Visible);
		// 小尺寸骰子不画骰型角标（会糊），靠颜色 + 点数辨识
		DieWidget->bShowTypeLabel = !bCompact && DieSize >= 64.f;
		DieWidget->OnDieClicked.AddDynamic(this, &UDicePoolWidget::HandleDieClicked);

		USizeBox* Cell = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Cell->SetWidthOverride(DieSize);
		Cell->SetHeightOverride(DieSize);
		Cell->AddChild(DieWidget);

		if (UHorizontalBox* Row = Cast<UHorizontalBox>(DieContainer))
		{
			if (UHorizontalBoxSlot* CellSlot = Row->AddChildToHorizontalBox(Cell))
			{
				CellSlot->SetPadding(FMargin(bCompact ? 3.f : 4.f, 0.f));
				CellSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		else
		{
			DieContainer->AddChild(Cell);
		}

		DieWidgets.Add(DieWidget);
	}

	for (int32 Index = 0; Index < NumDice; ++Index)
	{
		UDiceDieWidget* DieWidget = DieWidgets.IsValidIndex(Index) ? DieWidgets[Index] : nullptr;
		if (!DieWidget)
		{
			continue;
		}

		const FDiceRoll& Die = PoolState.Dice[Index];
		const bool bChanged = DieWidget->bEmptySlot || DieWidget->Face != Die.Face || DieWidget->DiceType != Die.Type;
		if (bChanged || DieWidget->bBottomImmune != Die.bBottomImmune) DieWidget->SetDie(Die.Type, Die.Face, Die.bBottomImmune, bChanged);
		DieWidget->SetSelected(PoolState.PendingDieId != INDEX_NONE && Die.DieId == PoolState.PendingDieId);
	}
}

void UDicePoolWidget::RefreshTexts()
{
	if (PoolTitleText)
	{
		const FText Title = PoolTitle.IsEmpty()
			? FText::FromString(PoolState.OwnerIndex == 0 ? TEXT("玩家骰池") : TEXT("对手骰池"))
			: PoolTitle;
		PoolTitleText->SetText(Title);
		PoolTitleText->SetColorAndOpacity(FSlateColor(bIsActive ? DiceUI::Theme().Gold : DiceUI::Theme().TextDim));
	}

	if (PoolHintText)
	{
		const bool bHasPending = PoolState.PendingDieId != INDEX_NONE;
		PoolHintText->SetVisibility(bHasPending ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		PoolHintText->SetText(FText::FromString(TEXT("已选中 · 点击己方列落子")));
	}
}

void UDicePoolWidget::ApplyFrameStyle()
{
	if (!PoolFrame)
	{
		return;
	}

	if (PoolFrameMID)
	{
		PoolFrameMID->SetVectorParameterValue(TEXT("Color"),
			bIsActive ? FLinearColor(0.12f, 0.10f, 0.085f) : FLinearColor(0.07f, 0.065f, 0.075f));
		return;
	}

	const UDiceUIThemeSettings& Theme = DiceUI::Theme();
	PoolFrame->SetBrush(DiceUI::MakeRoundedBrush(
		bIsActive ? FLinearColor(0.12f, 0.10f, 0.085f, 0.88f) : FLinearColor(0.07f, 0.065f, 0.075f, 0.78f),
		12.f,
		bIsActive ? 1.5f : 1.f,
		bIsActive ? Theme.Gold : FLinearColor(Theme.TextDim.R, Theme.TextDim.G, Theme.TextDim.B, 0.45f)));
}

UWidget* UDicePoolWidget::GetDieWidgetAt(const int32 Index) const
{
	return DieWidgets.IsValidIndex(Index) ? Cast<UWidget>(DieWidgets[Index].Get()) : nullptr;
}

void UDicePoolWidget::SetPendingDie(const int32 DieId)
{
	PoolState.PendingDieId = DieId;
	for (int32 Index = 0; Index < PoolState.Dice.Num() && DieWidgets.IsValidIndex(Index); ++Index)
	{
		if (UDiceDieWidget* DieWidget = DieWidgets[Index])
		{
			DieWidget->SetSelected(DieId != INDEX_NONE && PoolState.Dice[Index].DieId == DieId);
		}
	}
	RefreshTexts();
}

void UDicePoolWidget::NotifyDiePicked(const int32 PoolIndex)
{
	if (!PoolState.Dice.IsValidIndex(PoolIndex))
	{
		return;
	}
	OnDiePicked.Broadcast(PoolState.OwnerIndex, PoolIndex, PoolState.Dice[PoolIndex].DieId);
}

void UDicePoolWidget::SetPoolTitle(const FText& InTitle)
{
	PoolTitle = InTitle;
	RefreshTexts();
}

void UDicePoolWidget::HandleDieClicked(UDiceDieWidget* DieWidget)
{
	const int32 Index = DieWidgets.IndexOfByKey(DieWidget);
	if (Index != INDEX_NONE)
	{
		NotifyDiePicked(Index);
	}
}
