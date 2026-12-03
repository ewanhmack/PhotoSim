#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateStructs.h"
#include "PauseMenuWidget.generated.h"

class SWidgetSwitcher;
class SScrollBox;
struct FSlateBrush;
class UPhotoLibrarySubsystem;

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
	TSharedRef<SWidget> MakeMenuButton(const FString& Label, FOnClicked OnClicked) const;
	UPhotoLibrarySubsystem* GetPhotoLibrary() const;
	void RefreshGallery();
	void StepPhoto(int32 Direction);

	const FSlateBrush* GetCurrentBrush() const;

	FOptionalSize GetPhotoWidthOverride() const;
	FOptionalSize GetPhotoHeightOverride() const;

	FText GetPhotoCounterText() const;
	FText GetPhotoSettingsText() const;
	FText GetFavoriteButtonLabel() const;
	FSlateColor GetFavoriteButtonColor() const;
	FText GetDeleteButtonLabel() const;
	EVisibility GetEmptyLibraryTextVisibility() const;

	FReply OnResumeClicked();
	FReply OnGalleryClicked();
	FReply OnQuitClicked();
	FReply OnBackClicked();
	FReply OnThumbnailClicked(int32 PhotoIndex);
	FReply OnPrevClicked();
	FReply OnNextClicked();
	FReply OnFavoriteClicked();
	FReply OnDeleteClicked();

	TSharedPtr<SWidgetSwitcher> Switcher;
	TSharedPtr<SScrollBox> FilmstripBox;

	TArray<TSharedPtr<FSlateBrush>> GalleryBrushes;

	int32 CurrentPhotoIndex = 0;

	bool bConfirmingDelete = false;
};
