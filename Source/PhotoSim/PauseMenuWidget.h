#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PauseMenuWidget.generated.h"

class SWidgetSwitcher;
class SVerticalBox;
class UPhotoGalleryWidget;

UCLASS()
class PHOTOSIM_API UPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	FSimpleDelegate OnResumeRequested;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	FReply OnResumeClicked();
	FReply OnGalleryClicked();
	FReply OnSettingsClicked();
	FReply OnQuitClicked();
	void OnGalleryClosed();

	FReply OnLayoutsClicked();
	FReply OnSettingsBackClicked();
	FReply OnLayoutsBackClicked();

	void RefreshControlsLayout();

	// Page indices within Switcher - named since OnClicked handlers jump between them directly.
	static constexpr int32 MainMenuPageIndex = 0;
	static constexpr int32 GalleryPageIndex = 1;
	static constexpr int32 SettingsPageIndex = 2;
	static constexpr int32 LayoutsPageIndex = 3;

	TSharedPtr<SWidgetSwitcher> Switcher;
	TSharedPtr<SVerticalBox> KeyboardBindingsColumn;
	TSharedPtr<SVerticalBox> GamepadBindingsColumn;

	UPROPERTY(Transient)
	TObjectPtr<UPhotoGalleryWidget> GalleryInstance;
};
