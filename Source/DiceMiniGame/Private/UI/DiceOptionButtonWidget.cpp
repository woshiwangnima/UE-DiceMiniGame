// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceOptionButtonWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "UI/DiceUIThemeUtils.h"

TSharedRef<SWidget> UDiceOptionButtonWidget::RebuildWidget()
{
	if (WidgetTree && WidgetTree->RootWidget == nullptr)
	{
		const UDiceUIThemeSettings& Theme = DiceUI::Theme();

		Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("OptionButton"));
		WidgetTree->RootWidget = Button;

		LabelText = DiceUI::MakeText(WidgetTree, TEXT("OptionLabel"), Label, Theme.HeaderFontSize, Theme.TextInk, true, false);
		LabelText->SetJustification(ETextJustify::Center);
		Button->AddChild(LabelText);
		if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(LabelText->Slot))
		{
			LabelSlot->SetHorizontalAlignment(HAlign_Center);
			LabelSlot->SetVerticalAlignment(VAlign_Center);
		}

		Button->OnClicked.AddDynamic(this, &UDiceOptionButtonWidget::HandleClicked);
	}

	return Super::RebuildWidget();
}

void UDiceOptionButtonWidget::InitOption(const int32 InRowId, const int32 InOptionIndex, const FText& InLabel, const bool bInSelected, const FLinearColor& InAccent)
{
	RowId = InRowId;
	OptionIndex = InOptionIndex;
	Label = InLabel;
	bSelected = bInSelected;
	AccentColor = InAccent;

	if (LabelText)
	{
		LabelText->SetText(InLabel);
	}
	ApplyStyle();
}

void UDiceOptionButtonWidget::SetSelected(const bool bInSelected)
{
	bSelected = bInSelected;
	ApplyStyle();
}

void UDiceOptionButtonWidget::ApplyStyle()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();
	if (Button)
	{
		Button->SetBackgroundColor(bSelected ? AccentColor : Theme.StoneWarm);
	}
	if (LabelText)
	{
		LabelText->SetColorAndOpacity(FSlateColor(bSelected ? Theme.TextInk : Theme.TextInk));
	}
}

void UDiceOptionButtonWidget::HandleClicked()
{
	OnOptionClicked.Broadcast(RowId, OptionIndex);
}
