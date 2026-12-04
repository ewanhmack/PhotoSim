#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateStructs.h"
#include "PhotoGalleryWidget.generated.h"

class SScrollBox;
struct FSlateBrush;
struct FKey;
class UPhotoLibrarySubsystem;

// Browsable photo library, shared by the pause menu and the end-of-round screen - each embeds
// this as one page of its own switcher rather than duplicating the gallery layout.
UCLASS()
class PHOTOSIM_API UPhotoGalleryWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	FSimpleDelegate OnCloseRequested;

	// Jumps to the most recently captured photo and rebuilds the filmstrip - call before showing.
	void JumpToLatestPhoto();

	// Keyboard focus stays on whichever top-level widget is showing this as an embedded page, so
	// that widget's own NativeOnKeyDown forwards here instead of this one ever receiving focus
	// itself. Returns true if Key was a step key and was handled.
	bool HandleArrowKey(const FKey& Key);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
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

	FReply OnCloseClicked();
	FReply OnThumbnailClicked(int32 PhotoIndex);
	FReply OnPrevClicked();
	FReply OnNextClicked();
	FReply OnFavoriteClicked();
	FReply OnDeleteClicked();

	TSharedPtr<SScrollBox> FilmstripBox;

	TArray<TSharedPtr<FSlateBrush>> GalleryBrushes;

	int32 CurrentPhotoIndex = 0;

	bool bConfirmingDelete = false;
};
