#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GamepadVirtualCursorComponent.generated.h"

class UInputAction;
class UEnhancedInputComponent;
struct FInputActionValue;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PHOTOSIM_API UGamepadVirtualCursorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGamepadVirtualCursorComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetupInput(UEnhancedInputComponent* EnhancedInputComponent);

	UFUNCTION(BlueprintCallable, Category = "Gamepad Cursor")
	void EnableVirtualCursor();

	UFUNCTION(BlueprintCallable, Category = "Gamepad Cursor")
	void DisableVirtualCursor();

	static FVector2D ClampToViewport(const FVector2D& Position, const FVector2D& ViewportSize);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad Cursor")
	float CursorSpeed = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad Cursor")
	TObjectPtr<UInputAction> MoveCursorAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad Cursor")
	TObjectPtr<UInputAction> ClickAction;

protected:
	virtual void BeginPlay() override;

private:
	void Input_MoveCursor(const FInputActionValue& Value);
	void Input_ClickStarted(const FInputActionValue& Value);
	void Input_ClickCompleted(const FInputActionValue& Value);

	FVector2D StickInput = FVector2D::ZeroVector;
	FVector2D CursorPosition = FVector2D::ZeroVector;
	bool bEnabled = false;
};
