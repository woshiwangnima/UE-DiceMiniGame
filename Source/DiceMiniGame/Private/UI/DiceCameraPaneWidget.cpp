// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceCameraPaneWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DicePoolWidget.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "DiceUIThemeUtils.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"

void UDiceCameraPaneWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!Animator)
	{
		Animator = NewObject<UDiceUIAnimator>(this, TEXT("PaneAnimator"));
	}
}

void UDiceCameraPaneWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetPaneTitle(PaneTitle);
	EnsurePoolWidget();
}

void UDiceCameraPaneWidget::EnsurePoolWidget()
{
	if (!bCreatePool)
	{
		return;
	}

	if (Pool || !WidgetTree)
	{
		return;
	}

	// 标题文字所在的那一行，就是骰池要长的地方。
	// 这样无论是 C++ 默认布局还是蓝图自绘的机位窗，池子都会贴在文字右边。
	UPanelWidget* Host = PaneTitleText ? PaneTitleText->GetParent() : nullptr;
	if (!Host)
	{
		return;
	}

	Pool = CreateWidget<UDicePoolWidget>(this, PoolWidgetClass ? PoolWidgetClass.Get() : UDicePoolWidget::StaticClass());
	if (!Pool)
	{
		return;
	}

	Pool->OwnerIndex = PlayerIndex;
	Pool->bCompact = true;
	Pool->bShowFrame = false;
	Pool->bShowTitle = false;
	Pool->DieSize = PoolDieSize;

	UHorizontalBox* Row = Cast<UHorizontalBox>(Host);
	if (auto* Overlay = Cast<UOverlay>(Host))
	{
		const auto* OldSlot = CastChecked<UOverlaySlot>(PaneTitleText->Slot);
		const FMargin TitlePadding = OldSlot->GetPadding();
		const auto Alignment = OldSlot->GetVerticalAlignment();
		PaneTitleText->RemoveFromParent();
		Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		auto* RowSlot = Overlay->AddChildToOverlay(Row);
		RowSlot->SetHorizontalAlignment(HAlign_Fill);
		RowSlot->SetVerticalAlignment(Alignment);
		RowSlot->SetPadding(TitlePadding);
		Row->AddChildToHorizontalBox(PaneTitleText)->SetVerticalAlignment(VAlign_Center);
	}
	if (Row)
	{
		auto* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
		Scroll->SetOrientation(Orient_Horizontal);
		Scroll->AddChild(Pool);
		auto* SlotInRow = Row->AddChildToHorizontalBox(Scroll);
		SlotInRow->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		SlotInRow->SetPadding(FMargin(14.f,0.f,0.f,0.f));
	}
	else Host->AddChild(Pool);
}

TSharedRef<SWidget> UDiceCameraPaneWidget::RebuildWidget()
{
	if (WidgetTree && DiceUI::IsTreeEmpty(WidgetTree))
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UDiceCameraPaneWidget::BuildDefaultLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("PaneOverlay"));
	WidgetTree->RootWidget = Root;

	// 先建底板，没材质时作为兜底（后加的 CaptureImage 才盖在上面）
	if (!PaneMID)
	{
		FrameBorder = DiceUI::MakePanel(WidgetTree, TEXT("Frame"),
			FLinearColor(0.055f, 0.05f, 0.06f, 0.94f), 10.f, 1.f,
			FLinearColor(Theme.TextDim.R, Theme.TextDim.G, Theme.TextDim.B, 0.5f));
		FrameBorder->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		if (UOverlaySlot* FrameSlot = Root->AddChildToOverlay(FrameBorder))
		{
			FrameSlot->SetHorizontalAlignment(HAlign_Fill);
			FrameSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}

	CaptureImage = DiceUI::MakeMaterialImage(WidgetTree, TEXT("CaptureImage"), Theme.PaneMaterial, PaneMID,
		FLinearColor(0.06f, 0.055f, 0.065f, 0.95f), FLinearColor::White);
	if (CaptureImage)
	{
		// 关键：画面是纯显示，必须让点击穿透到骰池（否则骰子点不动）
		CaptureImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UOverlaySlot* ImageSlot = Root->AddChildToOverlay(CaptureImage))
		{
			ImageSlot->SetHorizontalAlignment(HAlign_Fill);
			ImageSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}

	if (PaneTitle.IsEmpty() && !bCreatePool)
	{
		ApplyBrush();
		ApplyTint(false);
		return;
	}

	// 标题：左下角小字 + 一枚金点，像取景器里的机位标识
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TitleRow"));
	if (UOverlaySlot* PanelSlot3 = Root->AddChildToOverlay(TitleRow))
	{
		PanelSlot3->SetHorizontalAlignment(HAlign_Fill);
		PanelSlot3->SetVerticalAlignment(VAlign_Bottom);
		PanelSlot3->SetPadding(FMargin(14.f, 0.f, 0.f, 10.f));
	}

	USizeBox* DotSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("LiveDotSize"));
	DotSize->SetWidthOverride(7.f);
	DotSize->SetHeightOverride(7.f);
	UImage* Dot = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("LiveDot"));
	Dot->SetBrush(DiceUI::MakeRoundedBrush(Theme.Gold, 3.f));
	Dot->SetVisibility(ESlateVisibility::HitTestInvisible);
	DotSize->AddChild(Dot);
	if (UHorizontalBoxSlot* DotSlot = TitleRow->AddChildToHorizontalBox(DotSize))
	{
		DotSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		DotSlot->SetVerticalAlignment(VAlign_Center);
		DotSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 2.f));
	}

	PaneTitleText = DiceUI::MakeText(WidgetTree, TEXT("PaneTitleText"),
		PaneTitle.IsEmpty() ? FText::FromString(TEXT("机位")) : PaneTitle,
		Theme.LogFontSize, Theme.TextBright, true, true);
	if (UHorizontalBoxSlot* TextSlot = TitleRow->AddChildToHorizontalBox(PaneTitleText))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}


	ApplyBrush();
	ApplyTint(false);
}

void UDiceCameraPaneWidget::SetRenderTarget(UTextureRenderTarget2D* InRenderTarget)
{
	RenderTarget = InRenderTarget;
	ApplyBrush();
}

void UDiceCameraPaneWidget::SetPaneTitle(const FText& InTitle)
{
	PaneTitle = InTitle;
	if (PaneTitleText)
	{
		PaneTitleText->SetText(InTitle);
		PaneTitleText->SetVisibility(InTitle.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UDiceCameraPaneWidget::ApplyBrush()
{
	if (PaneMID)
	{
		if (RenderTarget)
		{
			PaneMID->SetTextureParameterValue(TEXT("CaptureTexture"), RenderTarget);
			PaneMID->SetScalarParameterValue(TEXT("SrcWeight"), 1.f);
		}
		else
		{
			PaneMID->SetScalarParameterValue(TEXT("SrcWeight"), 0.f);
		}
		return;
	}

	if (CaptureImage)
	{
		if (RenderTarget)
		{
			CaptureImage->SetBrushResourceObject(RenderTarget);
			CaptureImage->SetDesiredSizeOverride(FVector2D(RenderTarget->SizeX, RenderTarget->SizeY));
		}
		else
		{
			CaptureImage->SetColorAndOpacity(FLinearColor::White * 0.2f);
		}
	}
}

void UDiceCameraPaneWidget::PlayRollReveal()
{
	CurrentReveal = 0.f;
	if (PaneMID)
	{
		PaneMID->SetScalarParameterValue(TEXT("Reveal"), 0.f);
	}

	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	OnRevealPlayed();

	TWeakObjectPtr<UDiceCameraPaneWidget> WeakThis(this);
	DiceUI::Play(Animator, RevealDuration, EDiceEase::OutCubic,
		[WeakThis](const float Alpha)
		{
			UDiceCameraPaneWidget* Self = WeakThis.Get();
			if (!Self)
			{
				return;
			}
			Self->CurrentReveal = Alpha;
			if (Self->PaneMID)
			{
				Self->PaneMID->SetScalarParameterValue(TEXT("Reveal"), Alpha);
			}
			const float Scale = FMath::Lerp(0.94f, 1.f, Alpha);
			Self->SetRenderScale(FVector2D(Scale, Scale));
			Self->SetRenderOpacity(FMath::Lerp(0.35f, 1.f, Alpha));
		},
		[WeakThis]()
		{
			if (UDiceCameraPaneWidget* Self = WeakThis.Get())
			{
				Self->SetRenderScale(FVector2D(1.f, 1.f));
				Self->SetRenderOpacity(1.f);
			}
		});
}

void UDiceCameraPaneWidget::SetActive(const bool bInActive)
{
	if (bActive == bInActive)
	{
		return;
	}
	bActive = bInActive;
	ApplyTint(true);
}

void UDiceCameraPaneWidget::ApplyTint(const bool bAnimate)
{
	const UDiceUIThemeSettings& ThemeRef = DiceUI::Theme();
	const FLinearColor DimColor = ThemeRef.TextDim;
	const FLinearColor BrightColor = ThemeRef.TextBright;
	const float Target = bActive ? 1.f : 0.46f;

	TWeakObjectPtr<UDiceCameraPaneWidget> WeakThis(this);
	auto Apply = [WeakThis, DimColor, BrightColor](const float Alpha)
	{
		UDiceCameraPaneWidget* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}

		if (Self->PaneMID)
		{
			const FLinearColor FrameColor = FMath::Lerp(
				FLinearColor(0.34f, 0.31f, 0.28f, 1.f),
				FLinearColor(0.72f, 0.66f, 0.54f, 1.f),
				Alpha);
			Self->PaneMID->SetVectorParameterValue(TEXT("FrameColor"), FrameColor);
		}
		if (Self->CaptureImage)
		{
			const float Grey = FMath::Lerp(0.45f, 1.f, Alpha);
			Self->CaptureImage->SetColorAndOpacity(FLinearColor(Grey, Grey, Grey, 1.f));
		}
		if (Self->FrameBorder)
		{
			Self->FrameBorder->SetBrushColor(FMath::Lerp(
				FLinearColor(0.045f, 0.042f, 0.05f, 0.92f),
				FLinearColor(0.085f, 0.075f, 0.085f, 0.96f),
				Alpha));
		}
		if (Self->PaneTitleText)
		{
			Self->PaneTitleText->SetColorAndOpacity(FSlateColor(FMath::Lerp(DimColor, BrightColor, Alpha)));
		}
	};

	if (bAnimate)
	{
		const float From = bActive ? 0.f : 1.f;
		DiceUI::Play(Animator, 0.24f, EDiceEase::InOutSine, [Apply, From](const float Alpha)
		{
			Apply(FMath::Lerp(From, 1.f - From, Alpha));
		});
	}
	else
	{
		Apply(Target);
	}
}
