// Copyright Epic Games, Inc. All Rights Reserved.

#include "DiceMiniGame/Player/DicePlayerController.h"

#include "Blueprint/UserWidget.h"
#include "DiceMiniGame/Logging/DiceLog.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"

ADicePlayerController::ADicePlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
	bEnableTouchEvents = true;
	bEnableTouchOverEvents = true;
}

void ADicePlayerController::BeginPlay()
{
	Super::BeginPlay();

	// 默认就进 UI 模式：这是个 UI 驱动的骰子游戏
	EnterUIInputMode(nullptr);
}

void ADicePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// ---- Enhanced Input（配了资产才用） ----
	if (InputContext)
	{
		if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Subsystem->AddMappingContext(InputContext, 0);
			}
		}
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (SkipPresentationAction)
		{
			EIC->BindAction(SkipPresentationAction, ETriggerEvent::Started, this, &ADicePlayerController::HandleSkipPressed);
		}
		if (CancelSelectionAction)
		{
			EIC->BindAction(CancelSelectionAction, ETriggerEvent::Started, this, &ADicePlayerController::HandleCancelPressed);
		}
		if (RestartAction)
		{
			EIC->BindAction(RestartAction, ETriggerEvent::Started, this, &ADicePlayerController::HandleRestartPressed);
		}
	}

	// ---- 标准按键回退（没有资产也能玩） ----
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ADicePlayerController::HandleSkipPressed);
		InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ADicePlayerController::HandleCancelPressed);
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ADicePlayerController::HandleRestartPressed);
	}
}

void ADicePlayerController::EnterUIInputMode(UWidget* FocusWidget)
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	// 这是个 UI 驱动的游戏：对局/设置都用 UIOnly（鼠标完全不进游戏视口，UMG 点选最稳）
	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetWidgetToFocus(FocusWidget ? FocusWidget->TakeWidget() : TSharedPtr<SWidget>());
	SetInputMode(InputMode);

	UE_LOG(LogDice, Log, TEXT("输入模式：UIOnly（光标已显示，焦点=%s）"), *GetNameSafe(FocusWidget));
}

void ADicePlayerController::EnterGameInputMode()
{
	bShowMouseCursor = false;

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);

	UE_LOG(LogDice, Log, TEXT("输入模式：GameOnly"));
}

void ADicePlayerController::HandleSkipPressed()
{
	OnSkipPresentation.Broadcast();
}

void ADicePlayerController::HandleCancelPressed()
{
	OnCancelSelection.Broadcast();
}

void ADicePlayerController::HandleRestartPressed()
{
	OnRestartToSetup.Broadcast();
}
