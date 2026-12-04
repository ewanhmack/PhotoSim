#include "PhotoGalleryWidget.h"
#include "PhotoLibrarySubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "InputCoreTypes.h"
#include "WidgetHelpers.h"

namespace
{
	const FVector2D MaxPhotoSize(720.f, 440.f);
}

void UPhotoGalleryWidget::JumpToLatestPhoto()
{
	if (UPhotoLibrarySubsystem* Library = GetPhotoLibrary())
	{
		CurrentPhotoIndex = Library->GetPhotos().Num() - 1;
	}
	bConfirmingDelete = false;
	RefreshGallery();
}

TSharedRef<SWidget> UPhotoGalleryWidget::RebuildWidget()
{
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 28);

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().AutoWidth()
			[ MakeMenuButton(TEXT("< Back"), FOnClicked::CreateUObject(this, &UPhotoGalleryWidget::OnCloseClicked)) ]

			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("GALLERY")))
				.Font(TitleFont)
				.ColorAndOpacity(FLinearColor::White)
			]

			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_UObject(this, &UPhotoGalleryWidget::GetPhotoCounterText)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.6f))
			]
		]

		+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SOverlay)

			+ SOverlay::Slot()
			[
				SNew(SBox)
				.WidthOverride_UObject(this, &UPhotoGalleryWidget::GetPhotoWidthOverride)
				.HeightOverride_UObject(this, &UPhotoGalleryWidget::GetPhotoHeightOverride)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.2f))
					.Padding(FMargin(4.f))
					[
						SNew(SImage).Image_UObject(this, &UPhotoGalleryWidget::GetCurrentBrush)
					]
				]
			]

			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(14.f)
			[
				SNew(STextBlock)
				.Text_UObject(this, &UPhotoGalleryWidget::GetPhotoSettingsText)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.85f))
			]

			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("No photos yet.")))
				.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.5f))
				.Visibility_UObject(this, &UPhotoGalleryWidget::GetEmptyLibraryTextVisibility)
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 6.f, 0.f)
			[ MakeMenuButton(TEXT("<"), FOnClicked::CreateUObject(this, &UPhotoGalleryWidget::OnPrevClicked)) ]

			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SBox).HeightOverride(56.f)
				[
					SAssignNew(FilmstripBox, SScrollBox)
					.Orientation(Orient_Horizontal)
				]
			]

			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
			[ MakeMenuButton(TEXT(">"), FOnClicked::CreateUObject(this, &UPhotoGalleryWidget::OnNextClicked)) ]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f).HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.ContentPadding(FMargin(0.f))
				.OnClicked(FOnClicked::CreateUObject(this, &UPhotoGalleryWidget::OnFavoriteClicked))
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.08f))
					.Padding(FMargin(20.f, 10.f))
					[
						SNew(STextBlock)
						.Text_UObject(this, &UPhotoGalleryWidget::GetFavoriteButtonLabel)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity_UObject(this, &UPhotoGalleryWidget::GetFavoriteButtonColor)
					]
				]
			]

			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.ContentPadding(FMargin(0.f))
				.OnClicked(FOnClicked::CreateUObject(this, &UPhotoGalleryWidget::OnDeleteClicked))
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.08f))
					.Padding(FMargin(20.f, 10.f))
					[
						SNew(STextBlock)
						.Text_UObject(this, &UPhotoGalleryWidget::GetDeleteButtonLabel)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity(FLinearColor(1.f, 0.4f, 0.35f))
					]
				]
			]
		];
}

UPhotoLibrarySubsystem* UPhotoGalleryWidget::GetPhotoLibrary() const
{
	UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(this);
	return GameInstance != nullptr ? GameInstance->GetSubsystem<UPhotoLibrarySubsystem>() : nullptr;
}

void UPhotoGalleryWidget::RefreshGallery()
{
	GalleryBrushes.Empty();
	if (FilmstripBox.IsValid())
	{
		FilmstripBox->ClearChildren();
	}

	UPhotoLibrarySubsystem* Library = GetPhotoLibrary();
	const TArray<FPhotoRecord> EmptyPhotos;
	const TArray<FPhotoRecord>& Photos = Library != nullptr ? Library->GetPhotos() : EmptyPhotos;

	for (const FPhotoRecord& Record : Photos)
	{
		TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
		if (Record.Texture != nullptr)
		{
			Brush->SetResourceObject(Record.Texture);
			Brush->ImageSize = FVector2D(Record.Texture->GetSizeX(), Record.Texture->GetSizeY());
			Brush->DrawAs = ESlateBrushDrawType::Image;
		}
		GalleryBrushes.Add(Brush);
	}

	CurrentPhotoIndex = FMath::Clamp(CurrentPhotoIndex, 0, FMath::Max(Photos.Num() - 1, 0));

	if (!FilmstripBox.IsValid())
	{
		return;
	}

	for (int32 Index = 0; Index < GalleryBrushes.Num(); ++Index)
	{
		FilmstripBox->AddSlot()
		.Padding(FMargin(3.f, 0.f))
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(0.f))
			.OnClicked(FOnClicked::CreateUObject(this, &UPhotoGalleryWidget::OnThumbnailClicked, Index))
			[
				SNew(SBox)
				.WidthOverride(64.f)
				.HeightOverride(40.f)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor_Lambda([this, Index]()
					{
						return Index == CurrentPhotoIndex ? FLinearColor(1.f, 1.f, 1.f, 0.9f) : FLinearColor(1.f, 1.f, 1.f, 0.15f);
					})
					.Padding(FMargin(2.f))
					[
						SNew(SImage).Image(GalleryBrushes[Index].Get())
					]
				]
			]
		];
	}
}

void UPhotoGalleryWidget::StepPhoto(int32 Direction)
{
	UPhotoLibrarySubsystem* Library = GetPhotoLibrary();
	const int32 Num = Library != nullptr ? Library->GetPhotos().Num() : 0;
	if (Num == 0)
	{
		return;
	}

	CurrentPhotoIndex = ((CurrentPhotoIndex + Direction) % Num + Num) % Num;
	bConfirmingDelete = false;
}

const FSlateBrush* UPhotoGalleryWidget::GetCurrentBrush() const
{
	return GalleryBrushes.IsValidIndex(CurrentPhotoIndex) ? GalleryBrushes[CurrentPhotoIndex].Get() : nullptr;
}

FOptionalSize UPhotoGalleryWidget::GetPhotoWidthOverride() const
{
	const FSlateBrush* Brush = GetCurrentBrush();
	if (Brush == nullptr)
	{
		return MaxPhotoSize.X;
	}
	return ComputeAspectFitSize(Brush->ImageSize.X, Brush->ImageSize.Y, MaxPhotoSize.X, MaxPhotoSize.Y).X;
}

FOptionalSize UPhotoGalleryWidget::GetPhotoHeightOverride() const
{
	const FSlateBrush* Brush = GetCurrentBrush();
	if (Brush == nullptr)
	{
		return MaxPhotoSize.Y;
	}
	return ComputeAspectFitSize(Brush->ImageSize.X, Brush->ImageSize.Y, MaxPhotoSize.X, MaxPhotoSize.Y).Y;
}

FText UPhotoGalleryWidget::GetPhotoCounterText() const
{
	UPhotoLibrarySubsystem* Library = GetPhotoLibrary();
	const int32 Num = Library != nullptr ? Library->GetPhotos().Num() : 0;
	if (Num == 0)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("%d / %d"), CurrentPhotoIndex + 1, Num));
}

FText UPhotoGalleryWidget::GetPhotoSettingsText() const
{
	UPhotoLibrarySubsystem* Library = GetPhotoLibrary();
	if (Library == nullptr || !Library->GetPhotos().IsValidIndex(CurrentPhotoIndex))
	{
		return FText::GetEmpty();
	}

	const FPhotoMetadata& Metadata = Library->GetPhotos()[CurrentPhotoIndex].Metadata;
	return FText::FromString(FString::Printf(TEXT("%s\nf/%.1f  1/%.0f  ISO %.0f  %.0fmm\n%s"),
		*Metadata.CameraBodyName,
		Metadata.Aperture,
		Metadata.ShutterSpeed,
		Metadata.ISO,
		Metadata.FocalLengthMM,
		*Metadata.Timestamp.ToString(TEXT("%Y-%m-%d  %H:%M"))));
}

FText UPhotoGalleryWidget::GetFavoriteButtonLabel() const
{
	UPhotoLibrarySubsystem* Library = GetPhotoLibrary();
	const bool bFavorite = Library != nullptr && Library->GetPhotos().IsValidIndex(CurrentPhotoIndex) && Library->GetPhotos()[CurrentPhotoIndex].bFavorite;
	return FText::FromString(bFavorite ? TEXT("Favorited") : TEXT("Favorite"));
}

FSlateColor UPhotoGalleryWidget::GetFavoriteButtonColor() const
{
	UPhotoLibrarySubsystem* Library = GetPhotoLibrary();
	const bool bFavorite = Library != nullptr && Library->GetPhotos().IsValidIndex(CurrentPhotoIndex) && Library->GetPhotos()[CurrentPhotoIndex].bFavorite;
	return bFavorite ? FSlateColor(FLinearColor(1.f, 0.78f, 0.1f)) : FSlateColor(FLinearColor::White);
}

FText UPhotoGalleryWidget::GetDeleteButtonLabel() const
{
	return FText::FromString(bConfirmingDelete ? TEXT("Confirm Delete?") : TEXT("Delete"));
}

EVisibility UPhotoGalleryWidget::GetEmptyLibraryTextVisibility() const
{
	return GalleryBrushes.Num() == 0 ? EVisibility::Visible : EVisibility::Collapsed;
}

FReply UPhotoGalleryWidget::OnCloseClicked()
{
	OnCloseRequested.ExecuteIfBound();
	return FReply::Handled();
}

FReply UPhotoGalleryWidget::OnThumbnailClicked(int32 PhotoIndex)
{
	CurrentPhotoIndex = PhotoIndex;
	bConfirmingDelete = false;
	return FReply::Handled();
}

FReply UPhotoGalleryWidget::OnPrevClicked()
{
	StepPhoto(-1);
	return FReply::Handled();
}

FReply UPhotoGalleryWidget::OnNextClicked()
{
	StepPhoto(1);
	return FReply::Handled();
}

FReply UPhotoGalleryWidget::OnFavoriteClicked()
{
	UPhotoLibrarySubsystem* Library = GetPhotoLibrary();
	if (Library != nullptr && Library->GetPhotos().IsValidIndex(CurrentPhotoIndex))
	{
		Library->ToggleFavorite(Library->GetPhotos()[CurrentPhotoIndex].Id);
	}
	return FReply::Handled();
}

FReply UPhotoGalleryWidget::OnDeleteClicked()
{
	UPhotoLibrarySubsystem* Library = GetPhotoLibrary();
	if (Library == nullptr || !Library->GetPhotos().IsValidIndex(CurrentPhotoIndex))
	{
		return FReply::Handled();
	}

	if (!bConfirmingDelete)
	{
		bConfirmingDelete = true;
		return FReply::Handled();
	}

	Library->DeletePhoto(Library->GetPhotos()[CurrentPhotoIndex].Id);
	bConfirmingDelete = false;
	RefreshGallery();
	return FReply::Handled();
}

bool UPhotoGalleryWidget::HandleArrowKey(const FKey& Key)
{
	if (Key == EKeys::Left)
	{
		StepPhoto(-1);
		return true;
	}
	if (Key == EKeys::Right)
	{
		StepPhoto(1);
		return true;
	}
	return false;
}

FReply UPhotoGalleryWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (HandleArrowKey(InKeyEvent.GetKey()))
	{
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
