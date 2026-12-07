// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceModeSelectWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/DiceUIThemeUtils.h"

TSharedRef<SWidget> UDiceModeSelectWidget::RebuildWidget()
{
	if (!bLayoutBuilt && WidgetTree && WidgetTree->RootWidget == nullptr)
	{
		BuildLayout();
		bLayoutBuilt = true;
	}
	return Super::RebuildWidget();
}

void UDiceModeSelectWidget::BuildLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ModeRoot"));
	WidgetTree->RootWidget = Root;

	TObjectPtr<UMaterialInstanceDynamic> BackgroundMID = nullptr;
	if (UBorder* Background = DiceUI::MakeMaterialPanel(WidgetTree, TEXT("ModeBackground"), Theme.InkFieldMaterial, BackgroundMID, Theme.InkBlack, 0.f))
	{
		if (UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Background))
		{
			CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
			CanvasSlot->SetOffsets(FMargin(0.f));
		}
	}

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ModeContent"));
	if (UCanvasPanelSlot* ContentSlot = Root->AddChildToCanvas(Content))
	{
		ContentSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		ContentSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ContentSlot->SetAutoSize(true);
	}

	if (UVerticalBoxSlot* TitleSlot = Content->AddChildToVerticalBox(
		DiceUI::MakeText(WidgetTree, TEXT("ModeTitle"), FText::FromString(TEXT("骰局 · 选择挑战模式")), Theme.TotalScoreFontSize, Theme.Gold, true, true)))
	{
		TitleSlot->SetHorizontalAlignment(HAlign_Center);
		TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
	}

	auto AddModeButton = [&](FName Name, const TCHAR* Caption, const TCHAR* Sub, const bool bEnabled)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		Button->SetBackgroundColor(bEnabled ? Theme.StoneWarm : FLinearColor(Theme.StoneShadow.R, Theme.StoneShadow.G, Theme.StoneShadow.B, 0.7f));
		Button->SetIsEnabled(bEnabled);

		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(520.f);
		Box->SetHeightOverride(96.f);
		Box->AddChild(Button);
		if (UVerticalBoxSlot* ButtonSlot = Content->AddChildToVerticalBox(Box))
		{
			ButtonSlot->SetHorizontalAlignment(HAlign_Center);
			ButtonSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
		}

		UVerticalBox* TextBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Button->AddChild(TextBox);
		if (UButtonSlot* TextSlot = Cast<UButtonSlot>(TextBox->Slot))
		{
			TextSlot->SetHorizontalAlignment(HAlign_Center);
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}

		TextBox->AddChildToVerticalBox(DiceUI::MakeText(WidgetTree, FName(*FString::Printf(TEXT("%sTitle"), *Name.ToString())),
			FText::FromString(Caption), Theme.NameFontSize, bEnabled ? Theme.TextInk : Theme.TextDim, true, false));
		if (Sub && *Sub)
		{
			UTextBlock* SubText = DiceUI::MakeText(WidgetTree, FName(*FString::Printf(TEXT("%sSub"), *Name.ToString())),
				FText::FromString(Sub), Theme.LogFontSize, bEnabled ? Theme.TextInk : Theme.TextDim, false, false);
			SubText->SetJustification(ETextJustify::Center);
			TextBox->AddChildToVerticalBox(SubText);
		}
		return Button;
	};

	if (UButton* Single = AddModeButton(TEXT("ModeSingle"), TEXT("单人挑战"), TEXT("对战 AI，专注规则与平衡"), true))
	{
		Single->OnClicked.AddDynamic(this, &UDiceModeSelectWidget::HandleSinglePlayer);
	}
	if (UButton* Coop = AddModeButton(TEXT("ModeCoop"), TEXT("双人同屏"), TEXT("同一台设备轮流操作（热座）"), true))
	{
		Coop->OnClicked.AddDynamic(this, &UDiceModeSelectWidget::HandleLocalCoop);
	}
	if (UButton* Lan = AddModeButton(TEXT("ModeLan"), TEXT("局域网联机"), TEXT("预留功能，当前版本未开放"), bEnableLanOption))
	{
		Lan->OnClicked.AddDynamic(this, &UDiceModeSelectWidget::HandleLan);
	}

	HintText = DiceUI::MakeText(WidgetTree, TEXT("ModeHint"), FText::FromString(TEXT("选择后进入角色与棋盘设置")), Theme.LogFontSize, Theme.TextDim, false, false);
	if (UVerticalBoxSlot* HintSlot = Content->AddChildToVerticalBox(HintText))
	{
		HintSlot->SetHorizontalAlignment(HAlign_Center);
		HintSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
	}
}

void UDiceModeSelectWidget::HandleSinglePlayer() { ChooseMode(EDiceGameModeType::SinglePlayerAI); }
void UDiceModeSelectWidget::HandleLocalCoop() { ChooseMode(EDiceGameModeType::LocalCoop); }
void UDiceModeSelectWidget::HandleLan() { ChooseMode(EDiceGameModeType::LAN); }

void UDiceModeSelectWidget::ChooseMode(const EDiceGameModeType InMode)
{
	OnModeChosen.Broadcast(InMode);
}
