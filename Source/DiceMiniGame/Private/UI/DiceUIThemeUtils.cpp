// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceUIThemeUtils.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "DiceMiniGame/UI/DiceUIAnimator.h"
#include "DiceMiniGame/UI/DiceUIThemeSettings.h"
#include "Materials/MaterialInterface.h"
#include "Styling/CoreStyle.h"

namespace DiceUI
{
	const UDiceUIThemeSettings& Theme()
	{
		return UDiceUIThemeSettings::Get();
	}

	bool IsTreeEmpty(const UWidgetTree* Tree)
	{
		if (!Tree || !Tree->RootWidget)
		{
			return true;
		}

		// 空 WBP 常常带着一个自动生成的空 CanvasPanel 根：把它当成「没布局」，
		// 否则 C++ 的默认布局永远建不出来（HUD 会整块不可见）。
		if (const UPanelWidget* Panel = Cast<UPanelWidget>(Tree->RootWidget))
		{
			return Panel->GetChildrenCount() == 0;
		}

		return false;
	}

	float Duration(const float Seconds)
	{
		const UDiceUIThemeSettings& Settings = Theme();
		if (!Settings.bEnableAnimations)
		{
			return 0.f;
		}
		return FMath::Max(0.f, Seconds / FMath::Max(0.1f, Settings.AnimSpeed));
	}

	FSlateFontInfo MakeFont(const int32 Size, const bool bBold)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), FMath::Max(1, Size));
	}

	FSlateBrush MakeRoundedBrush(const FLinearColor& Color, const float CornerRadius, const float OutlineWidth, const FLinearColor& OutlineColor)
	{
		FSlateBrush Brush;
		Brush.TintColor = FSlateColor(Color);
		if (CornerRadius > 0.f)
		{
			Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
			Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(CornerRadius, CornerRadius, CornerRadius, CornerRadius));
			Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		}
		else
		{
			Brush.DrawAs = ESlateBrushDrawType::Box;
		}

		if (OutlineWidth > 0.f)
		{
			Brush.OutlineSettings.Width = OutlineWidth;
			Brush.OutlineSettings.Color = FSlateColor(OutlineColor);
		}
		return Brush;
	}

	void StyleText(UTextBlock* Text, const int32 Size, const FLinearColor& Color, const bool bBold, const bool bShadow)
	{
		if (!Text)
		{
			return;
		}

		Text->SetFont(MakeFont(Size, bBold));
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetShadowOffset(bShadow ? FVector2D(1.5f, 2.f) : FVector2D::ZeroVector);
		Text->SetShadowColorAndOpacity(bShadow ? FLinearColor(0.f, 0.f, 0.f, 0.75f) : FLinearColor::Transparent);
	}

	UTextBlock* MakeText(UWidgetTree* Tree, const FName Name, const FText& InText, const int32 Size, const FLinearColor& Color, const bool bBold, const bool bShadow)
	{
		if (!Tree)
		{
			return nullptr;
		}

		UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		if (!Text)
		{
			return nullptr;
		}

		Text->SetText(InText);
		StyleText(Text, Size, Color, bBold, bShadow);
		return Text;
	}

	UBorder* MakePanel(UWidgetTree* Tree, const FName Name, const FLinearColor& Color, const float CornerRadius, const float OutlineWidth, const FLinearColor& OutlineColor)
	{
		if (!Tree)
		{
			return nullptr;
		}

		UBorder* Panel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		if (!Panel)
		{
			return nullptr;
		}

		Panel->SetBrush(MakeRoundedBrush(Color, CornerRadius, OutlineWidth, OutlineColor));
		return Panel;
	}

	UMaterialInstanceDynamic* ApplyMaterial(UWidget* Owner, UImage* Image, const TSoftObjectPtr<UMaterialInterface>& Material)
	{
		if (!Owner || !Image || Material.IsNull())
		{
			return nullptr;
		}

		UMaterialInterface* Loaded = Material.LoadSynchronous();
		if (!Loaded)
		{
			return nullptr;
		}

		Image->SetBrushFromMaterial(Loaded);
		return Image->GetDynamicMaterial();
	}

	UMaterialInstanceDynamic* ApplyMaterialToBorder(UWidget* Owner, UBorder* Panel, const TSoftObjectPtr<UMaterialInterface>& Material)
	{
		if (!Owner || !Panel || Material.IsNull())
		{
			return nullptr;
		}

		UMaterialInterface* Loaded = Material.LoadSynchronous();
		if (!Loaded)
		{
			return nullptr;
		}

		Panel->SetBrushFromMaterial(Loaded);
		return Panel->GetDynamicMaterial();
	}

	UImage* MakeMaterialImage(UWidgetTree* Tree, const FName Name, const TSoftObjectPtr<UMaterialInterface>& Material, TObjectPtr<UMaterialInstanceDynamic>& OutMID, const FLinearColor& FallbackColor, const FLinearColor& Tint)
	{
		if (!Tree)
		{
			return nullptr;
		}

		UImage* Image = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
		if (!Image)
		{
			return nullptr;
		}

		OutMID = nullptr;
		if (UMaterialInterface* Loaded = Material.IsNull() ? nullptr : Material.LoadSynchronous())
		{
			Image->SetBrushFromMaterial(Loaded);
			OutMID = Image->GetDynamicMaterial();
		}
		else
		{
			Image->SetBrush(MakeRoundedBrush(FallbackColor));
		}

		Image->SetColorAndOpacity(Tint);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
		return Image;
	}

	UBorder* MakeMaterialPanel(UWidgetTree* Tree, const FName Name, const TSoftObjectPtr<UMaterialInterface>& Material, TObjectPtr<UMaterialInstanceDynamic>& OutMID, const FLinearColor& FallbackColor, const float CornerRadius, const FLinearColor& Tint)
	{
		if (!Tree)
		{
			return nullptr;
		}

		UBorder* Panel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		if (!Panel)
		{
			return nullptr;
		}

		OutMID = nullptr;
		if (UMaterialInterface* Loaded = Material.IsNull() ? nullptr : Material.LoadSynchronous())
		{
			Panel->SetBrushFromMaterial(Loaded);
			OutMID = Panel->GetDynamicMaterial();
		}
		else
		{
			Panel->SetBrush(MakeRoundedBrush(FallbackColor, CornerRadius));
		}

		Panel->SetBrushColor(Tint);
		return Panel;
	}

	int32 Play(UDiceUIAnimator* Animator, const float Seconds, const EDiceEase Ease, TFunction<void(float)> Update, TFunction<void()> Finish, const float Delay)
	{
		const float Scaled = Duration(Seconds);
		if (!Animator)
		{
			if (Update)
			{
				Update(1.f);
			}
			if (Finish)
			{
				Finish();
			}
			return INDEX_NONE;
		}
		return Animator->Play(Scaled, Ease, MoveTemp(Update), MoveTemp(Finish), Delay);
	}

	int32 PlayLoop(UDiceUIAnimator* Animator, const float Period, TFunction<void(float)> Update)
	{
		if (!Animator || !Theme().bEnableAnimations)
		{
			return INDEX_NONE;
		}
		return Animator->PlayLoop(FMath::Max(0.1f, Period / FMath::Max(0.1f, Theme().AnimSpeed)), EDiceEase::InOutSine, MoveTemp(Update));
	}
}
