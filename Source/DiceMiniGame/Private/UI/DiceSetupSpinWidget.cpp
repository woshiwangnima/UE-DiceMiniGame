// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceSetupSpinWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "UI/DiceUIThemeUtils.h"

TSharedRef<SWidget> UDiceSetupSpinWidget::RebuildWidget()
{
	if (WidgetTree && WidgetTree->RootWidget == nullptr)
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UDiceSetupSpinWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	RefreshTexts();
}

void UDiceSetupSpinWidget::BuildDefaultLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SpinRow"));
	WidgetTree->RootWidget = Row;

	// 标签（固定宽度，保证多行对齐）
	LabelText = DiceUI::MakeText(WidgetTree, TEXT("LabelText"), Label, Theme.HeaderFontSize, Theme.TextDim, false, false);
	if (USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("LabelBox")))
	{
		LabelBox->SetWidthOverride(LabelWidth);
		LabelBox->AddChild(LabelText);
		if (UHorizontalBoxSlot* BoxSlot = Row->AddChildToHorizontalBox(LabelBox))
		{
			BoxSlot->SetVerticalAlignment(VAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		}
	}

	auto MakeStepButton = [&](const TCHAR* Name, const TCHAR* Caption)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		Button->SetBackgroundColor(Theme.StoneWarm);
		if (USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()))
		{
			Box->SetWidthOverride(ButtonSize);
			Box->SetHeightOverride(ButtonSize);
			Box->AddChild(Button);
			Row->AddChildToHorizontalBox(Box);
		}
		UTextBlock* Text = DiceUI::MakeText(WidgetTree, FName(*FString::Printf(TEXT("%sText"), Name)), FText::FromString(Caption), Theme.HeaderFontSize + 4, Theme.TextInk, true, false);
		Button->AddChild(Text);
		if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(Text->Slot))
		{
			ButtonSlot->SetHorizontalAlignment(HAlign_Center);
			ButtonSlot->SetVerticalAlignment(VAlign_Center);
		}
		return Button;
	};

	MinusButton = MakeStepButton(TEXT("MinusButton"), TEXT("-"));

	ValueText = DiceUI::MakeText(WidgetTree, TEXT("ValueText"), FText::AsNumber(Value), Theme.HeaderFontSize + 6, Theme.TextBright, true, true);
	if (UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueText))
	{
		ValueSlot->SetVerticalAlignment(VAlign_Center);
		ValueSlot->SetHorizontalAlignment(HAlign_Center);
		ValueSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	PlusButton = MakeStepButton(TEXT("PlusButton"), TEXT("+"));

	if (MinusButton)
	{
		MinusButton->OnClicked.AddDynamic(this, &UDiceSetupSpinWidget::HandleMinusClicked);
	}
	if (PlusButton)
	{
		PlusButton->OnClicked.AddDynamic(this, &UDiceSetupSpinWidget::HandlePlusClicked);
	}
}

void UDiceSetupSpinWidget::InitSpin(const int32 InSpinId, const FText& InLabel, const int32 InValue, const int32 InMin, const int32 InMax)
{
	SpinId = InSpinId;
	Label = InLabel;
	MinValue = InMin;
	MaxValue = FMath::Max(InMin, InMax);
	Value = FMath::Clamp(InValue, MinValue, MaxValue);
	RefreshTexts();
}

void UDiceSetupSpinWidget::SetValueSilently(const int32 InValue)
{
	Value = FMath::Clamp(InValue, MinValue, MaxValue);
	RefreshTexts();
}

void UDiceSetupSpinWidget::ApplyValue(const int32 InValue)
{
	const int32 Clamped = FMath::Clamp(InValue, MinValue, MaxValue);
	if (Clamped == Value)
	{
		return;
	}
	Value = Clamped;
	RefreshTexts();
	OnValueChanged.Broadcast(SpinId, Value);
}

void UDiceSetupSpinWidget::HandleMinusClicked()
{
	ApplyValue(Value - 1);
}

void UDiceSetupSpinWidget::HandlePlusClicked()
{
	ApplyValue(Value + 1);
}

void UDiceSetupSpinWidget::RefreshTexts()
{
	if (LabelText)
	{
		LabelText->SetText(Label);
	}
	if (ValueText)
	{
		ValueText->SetText(FText::AsNumber(Value));
	}
	if (MinusButton)
	{
		MinusButton->SetIsEnabled(Value > MinValue);
	}
	if (PlusButton)
	{
		PlusButton->SetIsEnabled(Value < MaxValue);
	}
}
