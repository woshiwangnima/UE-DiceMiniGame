// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceCharacterPlateWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "DiceMiniGame/Libraries/DicePaletteLibrary.h"
#include "DiceMiniGame/Libraries/DiceTypeLibrary.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "DiceMiniGame/UI/DiceDieWidget.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "DiceUIThemeUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

void UDiceCharacterPlateWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!Animator)
	{
		Animator = NewObject<UDiceUIAnimator>(this, TEXT("PlateAnimator"));
	}

	RefreshTexts();
	ApplyActiveStyle();
}

TSharedRef<SWidget> UDiceCharacterPlateWidget::RebuildWidget()
{
	if (WidgetTree && DiceUI::IsTreeEmpty(WidgetTree))
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UDiceCharacterPlateWidget::BuildDefaultLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PlateRoot"));
	WidgetTree->RootWidget = Root;

	// 纹章 / 立绘位
	USizeBox* RuneBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RuneBox"));
	RuneBox->SetWidthOverride(RuneSize);
	RuneBox->SetHeightOverride(RuneSize);
	RuneImage = DiceUI::MakeMaterialImage(WidgetTree, TEXT("RuneImage"), Theme.RuneMaterial, RuneMID,
		FLinearColor(0.08f, 0.07f, 0.08f, 0.f), FLinearColor::White);
	if (RuneImage)
	{
		if (RuneMID)
		{
			RuneMID->SetVectorParameterValue(TEXT("Ink"), Theme.Bone);
			RuneMID->SetVectorParameterValue(TEXT("Accent"), Theme.InkRed);
			RuneMID->SetScalarParameterValue(TEXT("Seed"), bIsOpponent ? 3.7f : 0.4f);
		}
		PortraitButton = WidgetTree->ConstructWidget<UButton>();
		PortraitButton->SetBackgroundColor(FLinearColor::Transparent);
		PortraitButton->AddChild(RuneImage);
		PortraitButton->OnClicked.AddDynamic(this, &UDiceCharacterPlateWidget::ClickPortrait);
		RuneBox->AddChild(PortraitButton);
	}

	if (UVerticalBoxSlot* PanelSlot4 = Root->AddChildToVerticalBox(RuneBox))
	{
		PanelSlot4->SetHorizontalAlignment(HAlign_Center);
	}

	// 名字（两侧带装饰括号）
	NameText = DiceUI::MakeText(WidgetTree, TEXT("NameText"), CharacterName, Theme.NameFontSize, Theme.TextBright, true, true);
	NameText->SetJustification(ETextJustify::Center);
	UButton* NameButton = WidgetTree->ConstructWidget<UButton>();
	NameButton->SetBackgroundColor(FLinearColor::Transparent);
	NameButton->AddChild(NameText);
	NameButton->OnClicked.AddDynamic(this, &UDiceCharacterPlateWidget::ToggleSkill);
	if (UVerticalBoxSlot* PanelSlot5 = Root->AddChildToVerticalBox(NameButton))
	{
		PanelSlot5->SetHorizontalAlignment(HAlign_Center);
		PanelSlot5->SetPadding(FMargin(0.f, 2.f, 0.f, 0.f));
	}

	SkillPopup = DiceUI::MakePanel(WidgetTree, TEXT("SkillPopup"), FLinearColor(0.03f,0.03f,0.04f,0.82f), 8.f, 1.f, Theme.Gold);
	SkillText = DiceUI::MakeText(WidgetTree, TEXT("SkillText"), SkillDescription, Theme.LogFontSize, Theme.TextBright, false, true);
	SkillText->SetAutoWrapText(true);
	SkillPopup->SetContent(SkillText);
	Root->AddChildToVerticalBox(SkillPopup);
	SkillPopup->SetVisibility(ESlateVisibility::Collapsed);

	// 总分
	ScoreText = DiceUI::MakeText(WidgetTree, TEXT("ScoreText"), FText::AsNumber(Score), Theme.TotalScoreFontSize, Theme.Gold, true, true);
	ScoreText->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* ScoreSlot = Root->AddChildToVerticalBox(ScoreText))
	{
		ScoreSlot->SetHorizontalAlignment(HAlign_Center);
	}

	// 骰袋：分数下方，横向 [骰子][×N] 列表
	BagRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("BagRow"));
	if (UVerticalBoxSlot* BagSlot = Root->AddChildToVerticalBox(BagRow))
	{
		BagSlot->SetHorizontalAlignment(HAlign_Center);
		BagSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
	}
}

void UDiceCharacterPlateWidget::ToggleSkill()
{
	if (!SkillPopup || !SkillText) return;
	SkillText->SetText(SkillDescription);
	SkillPopup->SetVisibility(SkillPopup->GetVisibility() == ESlateVisibility::Collapsed ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UDiceCharacterPlateWidget::ClickPortrait() { OnPortraitAction.Broadcast(PlayerIndex); }

void UDiceCharacterPlateWidget::SetRedrawCount(int32 Count, bool bCanUse)
{
	if (!PortraitButton) return;
	PortraitButton->SetIsEnabled(bCanUse && Count > 0);
	PortraitButton->SetToolTipText(Count > 0 ? FText::FromString(FString::Printf(TEXT("重抽 · 剩余 %d 次"), Count)) : FText::GetEmpty());
}

void UDiceCharacterPlateWidget::SetCharacterName(const FText& InName)
{
	CharacterName = InName;
	RefreshTexts();
}

void UDiceCharacterPlateWidget::SetScore(const int32 InScore, const bool bAnimate)
{
	const int32 Previous = DisplayedScore;
	const int32 Target = FMath::Max(0, InScore);
	Score = Target;

	if (!bAnimate || Previous == Target || !ScoreText)
	{
		DisplayedScore = Target;
		RefreshTexts();
		return;
	}

	TWeakObjectPtr<UDiceCharacterPlateWidget> WeakThis(this);
	const int32 From = Previous;
	ScoreText->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	DiceUI::Play(Animator, 0.38f, EDiceEase::OutCubic,
		[WeakThis, From, Target](const float Alpha)
		{
			UDiceCharacterPlateWidget* Self = WeakThis.Get();
			if (!Self || !Self->ScoreText)
			{
				return;
			}
			Self->DisplayedScore = FMath::RoundToInt(FMath::Lerp(static_cast<float>(From), static_cast<float>(Target), Alpha));
			Self->ScoreText->SetText(FText::AsNumber(Self->DisplayedScore));
			const float Scale = 1.f + 0.16f * (1.f - Alpha);
			Self->ScoreText->SetRenderScale(FVector2D(Scale, Scale));
		},
		[WeakThis, Target]()
		{
			if (UDiceCharacterPlateWidget* Self = WeakThis.Get())
			{
				Self->DisplayedScore = Target;
				Self->RefreshTexts();
				if (Self->ScoreText)
				{
					Self->ScoreText->SetRenderScale(FVector2D(1.f, 1.f));
				}
			}
		});
}

void UDiceCharacterPlateWidget::SetActive(const bool bInActive)
{
	if (bIsActive == bInActive)
	{
		return;
	}
	bIsActive = bInActive;
	ApplyActiveStyle();

	// 轮到它时名字上下浮动（有节奏地「呼吸」），不轮到时归位
	if (bIsActive)
	{
		StartNameFloat();
	}
	else
	{
		StopNameFloat();
	}
}

void UDiceCharacterPlateWidget::StartNameFloat()
{
	if (!NameText || !Animator || NameFloatHandle != INDEX_NONE || !DiceUI::Theme().bEnableAnimations)
	{
		return;
	}

	TWeakObjectPtr<UTextBlock> WeakName(NameText);
	NameFloatHandle = Animator->PlayLoop(2.0f, EDiceEase::Linear, [WeakName](const float Phase)
	{
		if (UTextBlock* Text = WeakName.Get())
		{
			Text->SetRenderTranslation(FVector2D(0.f, FMath::Sin(Phase * 2.f * PI) * 5.f));
		}
	});
}

void UDiceCharacterPlateWidget::StopNameFloat()
{
	if (Animator && NameFloatHandle != INDEX_NONE)
	{
		Animator->Stop(NameFloatHandle);
		NameFloatHandle = INDEX_NONE;
	}
	if (NameText)
	{
		NameText->SetRenderTranslation(FVector2D::ZeroVector);
	}
}

void UDiceCharacterPlateWidget::SetBag(const FDiceBagState& InBag)
{

	if (!BagRow || !WidgetTree)
	{
		Bag = InBag;
		return;
	}

	for (const EDiceType Type : DiceType::GetCanonicalTypes())
	{
		const int32 Count = InBag.GetCount(Type);
		if (auto* Existing = BagEntries.Find(Type))
		{
			if (Count != Bag.GetCount(Type))
			{
				(*Existing)->SetVisibility(Count > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
				if (Count > 0) BagCounts.FindChecked(Type)->SetText(FText::FromString(FString::Printf(TEXT("×%d"), Count)));
			}
			continue;
		}

		UHorizontalBox* Entry = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (!Entry)
		{
			continue;
		}

		// 骰型色块（纯色 Border，颜色一定生效）+ 统一黑色 Dn 文字
		UBorder* Tile = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Tile->SetBrush(DiceUI::MakeRoundedBrush(UDicePaletteLibrary::GetDiceColor(Type), 6.f));
		Tile->SetHorizontalAlignment(HAlign_Center);
		Tile->SetVerticalAlignment(VAlign_Center);
		Tile->SetVisibility(ESlateVisibility::HitTestInvisible);

		UTextBlock* TypeLabel = DiceUI::MakeText(WidgetTree, NAME_None,
			UDiceTypeLibrary::GetTypeLabel(Type), 14, FLinearColor::Black, true, false);
		TypeLabel->SetJustification(ETextJustify::Center);
		TypeLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
		Tile->SetContent(TypeLabel);

		if (USizeBox* IconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass()))
		{
			IconBox->SetWidthOverride(BagDieSize);
			IconBox->SetHeightOverride(BagDieSize);
			IconBox->AddChild(Tile);
			if (UHorizontalBoxSlot* IconSlot = Entry->AddChildToHorizontalBox(IconBox))
			{
				IconSlot->SetVerticalAlignment(VAlign_Center);
			}
		}

		UTextBlock* CountText = DiceUI::MakeText(WidgetTree, NAME_None,
			FText::FromString(FString::Printf(TEXT("×%d"), Count)), 18, FLinearColor::Black, true, false);
		if (CountText)
		{
			if (UHorizontalBoxSlot* CountSlot = Entry->AddChildToHorizontalBox(CountText))
			{
				CountSlot->SetVerticalAlignment(VAlign_Center);
				CountSlot->SetPadding(FMargin(4.f, 0.f, 0.f, 0.f));
			}
		}

		BagEntries.Add(Type, Entry);
		BagCounts.Add(Type, CountText);
		Entry->SetVisibility(Count > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (UHorizontalBoxSlot* EntrySlot = BagRow->AddChildToHorizontalBox(Entry))
		{
			EntrySlot->SetVerticalAlignment(VAlign_Center);
			EntrySlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		}
	}
	Bag = InBag;
}

void UDiceCharacterPlateWidget::RefreshTexts()
{
	if (NameText)
	{
		NameText->SetText(CharacterName);
	}

	if (ScoreText)
	{
		ScoreText->SetText(FText::AsNumber(DisplayedScore));
	}
}

void UDiceCharacterPlateWidget::ApplyActiveStyle()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	if (NameText)
	{
		NameText->SetColorAndOpacity(FSlateColor(bIsActive ? Theme.TextBright : Theme.TextDim));
	}

	if (ScoreText)
	{
		ScoreText->SetColorAndOpacity(FSlateColor(bIsActive ? Theme.Gold : FMath::Lerp(Theme.Gold, Theme.TextDim, 0.45f)));
	}

	if (RuneImage)
	{
		RuneImage->SetColorAndOpacity(FLinearColor::White * (bIsActive ? 1.f : 0.62f));
	}
}
