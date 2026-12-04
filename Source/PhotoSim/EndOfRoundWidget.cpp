#include "EndOfRoundWidget.h"
#include "PhotoGalleryWidget.h"
#include "WidgetHelpers.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

void UEndOfRoundWidget::SetOutcome(EPhotoSimRoundState InOutcome, int32 InObjectivesCompleted, int32 InObjectivesTotal)
{
	Outcome = InOutcome;
	ObjectivesCompleted = InObjectivesCompleted;
	ObjectivesTotal = InObjectivesTotal;
}

TSharedRef<SWidget> UEndOfRoundWidget::RebuildWidget()
{
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 36);
	const FSlateFontInfo SubtitleFont = FCoreStyle::GetDefaultFontStyle("Regular", 16);

	const FLinearColor HeadlineColor = (Outcome == EPhotoSimRoundState::Won)
		? FLinearColor(0.4f, 0.9f, 0.5f)
		: FLinearColor(0.9f, 0.4f, 0.35f);

	TSharedRef<SWidget> ResultsPage =
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(STextBlock)
			.Text_UObject(this, &UEndOfRoundWidget::GetHeadlineText)
			.Font(TitleFont)
			.ColorAndOpacity(HeadlineColor)
		]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 32.f)
		[
			SNew(STextBlock)
			.Text_UObject(this, &UEndOfRoundWidget::GetSubtitleText)
			.Font(SubtitleFont)
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.7f))
		]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
			[ MakeMenuButton(TEXT("PLAY AGAIN"), FOnClicked::CreateUObject(this, &UEndOfRoundWidget::OnRestartClicked)) ]

			+ SHorizontalBox::Slot().AutoWidth()
			[ MakeMenuButton(TEXT("VIEW GALLERY"), FOnClicked::CreateUObject(this, &UEndOfRoundWidget::OnGalleryClicked)) ]
		];

	GalleryInstance = CreateWidget<UPhotoGalleryWidget>(GetOwningPlayer(), UPhotoGalleryWidget::StaticClass());
	GalleryInstance->OnCloseRequested.BindUObject(this, &UEndOfRoundWidget::OnGalleryClosed);

	return SNew(SOverlay)

		+ SOverlay::Slot()
		[
			MakeFlatColorBox(FLinearColor(0.f, 0.f, 0.f, 0.85f))
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SAssignNew(Switcher, SWidgetSwitcher)

			+ SWidgetSwitcher::Slot()
			[
				ResultsPage
			]

			+ SWidgetSwitcher::Slot()
			[
				GalleryInstance->TakeWidget()
			]
		];
}

FText UEndOfRoundWidget::GetHeadlineText() const
{
	return (Outcome == EPhotoSimRoundState::Won)
		? FText::FromString(TEXT("ALL SUBJECTS CAPTURED"))
		: FText::FromString(TEXT("OUT OF TIME"));
}

FText UEndOfRoundWidget::GetSubtitleText() const
{
	return FText::FromString(FString::Printf(TEXT("%d / %d subjects photographed"), ObjectivesCompleted, ObjectivesTotal));
}

FReply UEndOfRoundWidget::OnRestartClicked()
{
	OnRestartRequested.ExecuteIfBound();
	return FReply::Handled();
}

FReply UEndOfRoundWidget::OnGalleryClicked()
{
	if (GalleryInstance != nullptr)
	{
		GalleryInstance->JumpToLatestPhoto();
	}

	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(1);
	}
	return FReply::Handled();
}

void UEndOfRoundWidget::OnGalleryClosed()
{
	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(0);
	}
}

FReply UEndOfRoundWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (Switcher.IsValid() && Switcher->GetActiveWidgetIndex() == 1 && GalleryInstance != nullptr
		&& GalleryInstance->HandleArrowKey(InKeyEvent.GetKey()))
	{
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
