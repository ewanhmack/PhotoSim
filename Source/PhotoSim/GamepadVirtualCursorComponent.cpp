#include "GamepadVirtualCursorComponent.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/ConstructorHelpers.h"

UGamepadVirtualCursorComponent::UGamepadVirtualCursorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveCursorActionAsset(TEXT("/Game/PhotoSim/Input/IA_CursorMove.IA_CursorMove"));
	static ConstructorHelpers::FObjectFinder<UInputAction> ClickActionAsset(TEXT("/Game/PhotoSim/Input/IA_CursorClick.IA_CursorClick"));
	MoveCursorAction = MoveCursorActionAsset.Object;
	ClickAction = ClickActionAsset.Object;
}

void UGamepadVirtualCursorComponent::BeginPlay()
{
	Super::BeginPlay();
	CursorPosition = FSlateApplication::Get().GetCursorPos();
}

void UGamepadVirtualCursorComponent::SetupInput(UEnhancedInputComponent* EnhancedInputComponent)
{
	if (EnhancedInputComponent == nullptr)
	{
		return;
	}

	if (MoveCursorAction != nullptr)
	{
		EnhancedInputComponent->BindAction(MoveCursorAction, ETriggerEvent::Triggered, this, &UGamepadVirtualCursorComponent::Input_MoveCursor);
	}

	if (ClickAction != nullptr)
	{
		EnhancedInputComponent->BindAction(ClickAction, ETriggerEvent::Started, this, &UGamepadVirtualCursorComponent::Input_ClickStarted);
		EnhancedInputComponent->BindAction(ClickAction, ETriggerEvent::Completed, this, &UGamepadVirtualCursorComponent::Input_ClickCompleted);
	}
}

void UGamepadVirtualCursorComponent::EnableVirtualCursor()
{
	bEnabled = true;
	CursorPosition = FSlateApplication::Get().GetCursorPos();
	SetComponentTickEnabled(true);
}

void UGamepadVirtualCursorComponent::DisableVirtualCursor()
{
	bEnabled = false;
	StickInput = FVector2D::ZeroVector;
	SetComponentTickEnabled(false);
}

FVector2D UGamepadVirtualCursorComponent::ClampToViewport(const FVector2D& Position, const FVector2D& ViewportSize)
{
	return FVector2D(
		FMath::Clamp(Position.X, 0.0, FMath::Max(ViewportSize.X, 0.0)),
		FMath::Clamp(Position.Y, 0.0, FMath::Max(ViewportSize.Y, 0.0)));
}

void UGamepadVirtualCursorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bEnabled || StickInput.IsNearlyZero())
	{
		return;
	}

	if (GEngine == nullptr || GEngine->GameViewport == nullptr || GEngine->GameViewport->Viewport == nullptr)
	{
		return;
	}

	const FVector2D ViewportSize(GEngine->GameViewport->Viewport->GetSizeXY());
	CursorPosition = ClampToViewport(CursorPosition + StickInput * CursorSpeed * DeltaTime, ViewportSize);
	FSlateApplication::Get().SetCursorPos(CursorPosition);
}

void UGamepadVirtualCursorComponent::Input_MoveCursor(const FInputActionValue& Value)
{
	const FVector2D RawInput = Value.Get<FVector2D>();
	StickInput = FVector2D(RawInput.X, -RawInput.Y);
}

void UGamepadVirtualCursorComponent::Input_ClickStarted(const FInputActionValue& Value)
{
	if (!bEnabled)
	{
		return;
	}

	FSlateApplication::Get().OnMouseDown(TSharedPtr<FGenericWindow>(), EMouseButtons::Left, CursorPosition);
}

void UGamepadVirtualCursorComponent::Input_ClickCompleted(const FInputActionValue& Value)
{
	if (!bEnabled)
	{
		return;
	}

	FSlateApplication::Get().OnMouseUp(EMouseButtons::Left, CursorPosition);
}
