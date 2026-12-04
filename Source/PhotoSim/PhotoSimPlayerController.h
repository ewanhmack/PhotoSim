#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PhotoSimPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class UPauseMenuWidget;
class UStaminaWidget;
class UStartMenuWidget;
class UEndOfRoundWidget;
class UObjectiveTrackerWidget;
class UGamepadVirtualCursorComponent;
struct FInputActionValue;
enum class EPhotoSimRoundState : uint8;

UCLASS()
class PHOTOSIM_API APhotoSimPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	UInputMappingContext* InputMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	TSubclassOf<UPauseMenuWidget> PauseMenuWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	TSubclassOf<UStaminaWidget> StaminaWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Start Menu")
	TSubclassOf<UStartMenuWidget> StartMenuWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Round")
	TSubclassOf<UEndOfRoundWidget> EndOfRoundWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Round")
	TSubclassOf<UObjectiveTrackerWidget> ObjectiveTrackerWidgetClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Pause Menu")
	TObjectPtr<UInputMappingContext> PauseMappingContext;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Pause Menu")
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gamepad Cursor")
	TObjectPtr<UGamepadVirtualCursorComponent> GamepadCursor;

public:
	APhotoSimPlayerController();

protected:

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

public:
	UFUNCTION(BlueprintCallable, Category = "Pause Menu")
	void PauseGame();

	UFUNCTION(BlueprintCallable, Category = "Pause Menu")
	void ResumeGame();

	// Every mapping context currently driving this player - base gameplay, pause, and the
	// equipped camera's own context if any - for the read-only controls reference in the pause
	// menu. Not a general-purpose input query; scoped to exactly what that screen needs to show.
	TArray<UInputMappingContext*> GetMappingContextsForControlsDisplay() const;

private:
	void TogglePauseMenu(const FInputActionValue& Value);

	void ShowStartMenu();
	void HandleStartRequested();
	void HandleRoundStateChanged(EPhotoSimRoundState NewState);
	void HandleRestartRequested();

	UPROPERTY(Transient)
	TObjectPtr<UPauseMenuWidget> PauseMenuInstance;

	UPROPERTY()
	TObjectPtr<UStaminaWidget> StaminaWidgetInstance;

	UPROPERTY(Transient)
	TObjectPtr<UStartMenuWidget> StartMenuInstance;

	UPROPERTY(Transient)
	TObjectPtr<UEndOfRoundWidget> EndOfRoundInstance;

	UPROPERTY(Transient)
	TObjectPtr<UObjectiveTrackerWidget> ObjectiveTrackerInstance;

	bool bIsPaused = false;
};
