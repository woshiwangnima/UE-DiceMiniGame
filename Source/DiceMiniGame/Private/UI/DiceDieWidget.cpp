// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/UI/DiceDieWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "DiceMiniGame/Libraries/DiceTypeLibrary.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "DiceUIThemeUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

void UDiceDieWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!Animator)
	{
		Animator = NewObject<UDiceUIAnimator>(this, TEXT("DieAnimator"));
	}

	RefreshVisuals();
}

TSharedRef<SWidget> UDiceDieWidget::RebuildWidget()
{
	if (WidgetTree && DiceUI::IsTreeEmpty(WidgetTree))
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void UDiceDieWidget::BuildDefaultLayout()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();

	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("DieRoot"));
	WidgetTree->RootWidget = Root;

	TileImage = DiceUI::MakeMaterialImage(WidgetTree, TEXT("TileImage"), Theme.DieTileMaterial, TileMID,
		DiceUI::Theme().StoneShadow, FLinearColor::White);
	if (!TileImage && Frame)
	{
		// 蓝图自己摆了 Frame(Border) 的话就复用它
		Frame->SetBrush(DiceUI::MakeRoundedBrush(Theme.StoneShadow, 10.f));
	}
	if (TileImage)
	{
		if (UOverlaySlot* OverlaySlot = Root->AddChildToOverlay(TileImage))
		{
			OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
			OverlaySlot->SetVerticalAlignment(VAlign_Fill);
		}
	}

	// 点数：正中，墨色
	FaceText = DiceUI::MakeText(WidgetTree, TEXT("FaceText"), FText::GetEmpty(), Theme.FaceFontSize, Theme.TextInk, true, false);
	if (UOverlaySlot* OverlaySlot = Root->AddChildToOverlay(FaceText))
	{
		OverlaySlot->SetHorizontalAlignment(HAlign_Center);
		OverlaySlot->SetVerticalAlignment(VAlign_Center);
	}

	// 骰型：左上角小字（信息透明，GDD 12.3）
	TypeText = DiceUI::MakeText(WidgetTree, TEXT("TypeText"), FText::GetEmpty(), Theme.TypeFontSize, Theme.TextDim, true, false);
	if (UOverlaySlot* OverlaySlot = Root->AddChildToOverlay(TypeText))
	{
		OverlaySlot->SetHorizontalAlignment(HAlign_Left);
		OverlaySlot->SetVerticalAlignment(VAlign_Top);
		OverlaySlot->SetPadding(FMargin(8.f, 5.f, 0.f, 0.f));
	}

	// 免疫角标：右下角
	BadgeText = DiceUI::MakeText(WidgetTree, TEXT("BadgeText"), FText::GetEmpty(), Theme.TypeFontSize, Theme.Gold, true, false);
	if (UOverlaySlot* OverlaySlot = Root->AddChildToOverlay(BadgeText))
	{
		OverlaySlot->SetHorizontalAlignment(HAlign_Right);
		OverlaySlot->SetVerticalAlignment(VAlign_Bottom);
		OverlaySlot->SetPadding(FMargin(0.f, 0.f, 8.f, 4.f));
	}

	auto MakeHitTestInvisible = [](UWidget* Child)
	{
		if (Child)
		{
			Child->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	};
	MakeHitTestInvisible(FaceText);
	MakeHitTestInvisible(TypeText);
	MakeHitTestInvisible(BadgeText);
}

void UDiceDieWidget::SetDie(const EDiceType InType, const int32 InFace, const bool bInBottomImmune, const bool bAnimate)
{
	const bool bWasEmpty = bEmptySlot;

	DiceType = InType;
	Face = InFace;
	bBottomImmune = bInBottomImmune;
	bEmptySlot = false;

	RefreshVisuals();

	if (bWasEmpty && bAnimate)
	{
		PlaySlam();
	}
	else
	{
		ResetVisualTransform();
	}
}

void UDiceDieWidget::ClearDie(const bool bAnimate)
{
	const bool bHadDie = !bEmptySlot;

	bEmptySlot = true;
	bBottomImmune = false;
	bLocked = bAnchored = false;
	bSelected = false;

	if (PreviewState != EDicePreviewState::None)
	{
		PreviewState = EDicePreviewState::None;
		RefreshPulse();
	}

	if (bHadDie && bAnimate)
	{
		PlayDestroy();
	}
	else
	{
		RefreshVisuals();
		ResetVisualTransform();
	}
}

void UDiceDieWidget::SetPreviewState(const EDicePreviewState InState)
{
	if (PreviewState == InState)
	{
		return;
	}

	PreviewState = InState;
	RefreshVisuals();
	RefreshPulse();
}

void UDiceDieWidget::SetSelected(const bool bInSelected)
{
	if (bSelected == bInSelected)
	{
		return;
	}

	bSelected = bInSelected;
	RefreshVisuals();
	RefreshPulse();
}

FText UDiceDieWidget::GetLabel() const
{
	return bEmptySlot ? FText::GetEmpty() : UDiceTypeLibrary::MakeDiceLabel(DiceType, Face);
}

void UDiceDieWidget::ResetVisualTransform()
{
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	SetRenderScale(FVector2D(1.f, 1.f));
	SetRenderTransformAngle(0.f);
	SetRenderTranslation(FVector2D::ZeroVector);
	SetRenderOpacity(1.f);
}

FLinearColor UDiceDieWidget::ResolveFillColor() const
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();
	if (bEmptySlot)
	{
		return Theme.StoneShadow;
	}

	// 骰型配色只做「微染」，整体仍然是骨白：既有 GDD 12.4 的可访问性区分，又不破坏石板上的统一观感
	const FLinearColor TypeColor = UDiceTypeLibrary::GetColor(DiceType);
	return FMath::Lerp(Theme.Bone, TypeColor, 0.42f);
}

void UDiceDieWidget::RefreshVisuals()
{
	const UDiceUIThemeSettings& Theme = DiceUI::Theme();
	const bool bOccupied = !bEmptySlot;

	if (TypeText)
	{
		TypeText->SetText((bOccupied && bShowTypeLabel) ? UDiceTypeLibrary::GetTypeLabel(DiceType) : FText::GetEmpty());
		TypeText->SetColorAndOpacity(FSlateColor(bOccupied
			? FMath::Lerp(Theme.TextInk, Theme.TextDim, 0.55f)
			: Theme.TextDim));
	}

	if (FaceText)
	{
		FaceText->SetText((bOccupied && bShowFaceLabel) ? FText::AsNumber(Face) : FText::GetEmpty());
		FaceText->SetColorAndOpacity(FSlateColor(Theme.TextInk));
	}

	if (BadgeText)
	{
		const bool bDoomed = PreviewState == EDicePreviewState::Doomed;
		const bool bShowBadge = bDoomed || PreviewState == EDicePreviewState::Immune || (bOccupied && (bBottomImmune || bLocked || bAnchored));
		BadgeText->SetText(bShowBadge ? FText::FromString(bDoomed ? TEXT("×") : bLocked ? TEXT("锁") : PreviewState == EDicePreviewState::Immune || bBottomImmune ? TEXT("免") : TEXT("定")) : FText::GetEmpty());
		BadgeText->SetVisibility(bShowBadge ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		BadgeText->SetColorAndOpacity(FSlateColor(bDoomed ? Theme.Danger : Theme.Gold));
	}

	CurrentFill = ResolveFillColor();

	// ---- 预览状态决定外发光颜色 ----
	FLinearColor GlowColor = Theme.Gold;
	float Glow = 0.f;
	switch (PreviewState)
	{
	case EDicePreviewState::Legal:
		GlowColor = Theme.Safe;
		Glow = 0.45f;
		break;
	case EDicePreviewState::Doomed:
		GlowColor = Theme.Danger;
		Glow = 0.85f;
		break;
	case EDicePreviewState::Immune:
		GlowColor = Theme.Gold;
		Glow = 0.60f;
		break;
	default:
		break;
	}

	if (bSelected)
	{
		GlowColor = Theme.Gold;
		Glow = FMath::Max(Glow, 0.75f);
	}

	if (TileMID)
	{
		TileMID->SetVectorParameterValue(TEXT("Fill"), CurrentFill);
		TileMID->SetVectorParameterValue(TEXT("Ink"), Theme.TextInk);
		TileMID->SetVectorParameterValue(TEXT("GlowColor"), GlowColor);
		TileMID->SetScalarParameterValue(TEXT("Glow"), Glow);
		TileMID->SetScalarParameterValue(TEXT("Seed"), static_cast<float>(GetUniqueID() % 97) * 0.37f);
	}

	if (TileImage)
	{
		const FLinearColor Tint = (bOccupied || PreviewState == EDicePreviewState::Legal)
			? FLinearColor::White
			: FLinearColor(0.42f, 0.42f, 0.50f, 0.30f);	// 空格：压暗成凹槽
		TileImage->SetColorAndOpacity(Tint);
	}

	// 没有材质的退化路径：靠圆角笔刷 + 描边区分状态
	if (!TileMID)
	{
		if (TileImage)
		{
			const FLinearColor Outline = PreviewState == EDicePreviewState::None ? FLinearColor::Transparent : GlowColor;
			TileImage->SetBrush(DiceUI::MakeRoundedBrush(
				bOccupied ? CurrentFill : FMath::Lerp(Theme.StoneShadow, FLinearColor::Black, 0.35f),
				10.f, PreviewState == EDicePreviewState::None ? 0.f : 2.f, Outline));
		}
		if (Frame)
		{
			Frame->SetBrushColor(bOccupied ? CurrentFill : Theme.StoneShadow);
		}
	}

	OnDieRefreshed();
}

void UDiceDieWidget::RefreshPulse()
{
	const bool bShouldPulse = PreviewState != EDicePreviewState::None || (bSelected && !bEmptySlot);

	if (!bShouldPulse)
	{
		if (Animator && PulseHandle != INDEX_NONE)
		{
			Animator->Stop(PulseHandle);
			PulseHandle = INDEX_NONE;
		}
		if (TileMID)
		{
			TileMID->SetScalarParameterValue(TEXT("Glow"), 0.f);
		}
		return;
	}

	if (!Animator || PulseHandle != INDEX_NONE)
	{
		return;
	}

	TWeakObjectPtr<UDiceDieWidget> WeakThis(this);
	PulseHandle = DiceUI::PlayLoop(Animator, DiceUI::Theme().PreviewPulsePeriod, [WeakThis](const float Phase)
	{
		UDiceDieWidget* Self = WeakThis.Get();
		if (!Self || !Self->TileMID)
		{
			return;
		}
		Self->TileMID->SetScalarParameterValue(TEXT("Glow"), 0.30f + 0.62f * Phase);
	});
}

void UDiceDieWidget::PlaySlam()
{
	TWeakObjectPtr<UDiceDieWidget> WeakThis(this);
	ResetVisualTransform();

	DiceUI::Play(Animator, DiceUI::Theme().DieSlamDuration, EDiceEase::OutBack,
		[WeakThis](const float Alpha)
		{
			UDiceDieWidget* Self = WeakThis.Get();
			if (!Self)
			{
				return;
			}
			const float Scale = FMath::Lerp(1.32f, 1.f, Alpha);
			Self->SetRenderScale(FVector2D(Scale, Scale));
			Self->SetRenderTransformAngle(FMath::Lerp(-8.f, 0.f, Alpha));
			if (Self->TileMID && Self->PreviewState == EDicePreviewState::None && !Self->bSelected)
			{
				Self->TileMID->SetScalarParameterValue(TEXT("Glow"), FMath::Max(0.f, 0.85f * (1.f - Alpha)));
			}
		},
		[WeakThis]()
		{
			if (UDiceDieWidget* Self = WeakThis.Get())
			{
				Self->ResetVisualTransform();
				Self->OnDieSlammed();
			}
		});
}

void UDiceDieWidget::FlashProtection()
{
	if (!BadgeText) return;
	TWeakObjectPtr<UTextBlock> Badge(BadgeText);
	DiceUI::Play(Animator, 0.32f, EDiceEase::OutCubic, [Badge](float Alpha){
		if (Badge.IsValid()) Badge->SetRenderScale(FVector2D(FMath::Lerp(1.55f,1.f,Alpha)));
	}, [Badge](){ if (Badge.IsValid()) Badge->SetRenderScale(FVector2D(1.f)); });
}

void UDiceDieWidget::PlayDestroy()
{
	TWeakObjectPtr<UDiceDieWidget> WeakThis(this);

	DiceUI::Play(Animator, 0.18f, EDiceEase::InCubic,
		[WeakThis](const float Alpha)
		{
			UDiceDieWidget* Self = WeakThis.Get();
			if (!Self)
			{
				return;
			}
			const float Scale = FMath::Lerp(1.f, 0.74f, Alpha);
			Self->SetRenderScale(FVector2D(Scale, Scale));
			Self->SetRenderTransformAngle(FMath::Lerp(0.f, -12.f, Alpha));
			Self->SetRenderOpacity(FMath::Lerp(1.f, 0.15f, Alpha));
		},
		[WeakThis]()
		{
			if (UDiceDieWidget* Self = WeakThis.Get())
			{
				Self->ResetVisualTransform();
				Self->RefreshVisuals();
			}
		});
}

FReply UDiceDieWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Slate can deliver the confirming press as a double click instead of a second button-down.
	if (bClickable && !bEmptySlot && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}
	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}

FReply UDiceDieWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bClickable && !bEmptySlot && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OnDieClicked.Broadcast(this);
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
