#include "PauseMenuWidget.h"
#include "PhotoGalleryWidget.h"
#include "PhotoSimPlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "InputCoreTypes.h"
#include "WidgetHelpers.h"

TSharedRef<SWidget> UPauseMenuWidget::RebuildWidget()
{
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 28);
	const FSlateFontInfo ColumnHeaderFont = FCoreStyle::GetDefaultFontStyle("Bold", 16);

	TSharedRef<SVerticalBox> MainMenuPage =
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 28.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("PAUSED")))
			.Font(TitleFont)
			.ColorAndOpacity(FLinearColor::White)
		]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill).Padding(0.f, 6.f)
		[ MakeMenuButton(TEXT("Resume"), FOnClicked::CreateUObject(this, &UPauseMenuWidget::OnResumeClicked)) ]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill).Padding(0.f, 6.f)
		[ MakeMenuButton(TEXT("Gallery"), FOnClicked::CreateUObject(this, &UPauseMenuWidget::OnGalleryClicked)) ]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill).Padding(0.f, 6.f)
		[ MakeMenuButton(TEXT("Settings"), FOnClicked::CreateUObject(this, &UPauseMenuWidget::OnSettingsClicked)) ]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill).Padding(0.f, 6.f)
		[ MakeMenuButton(TEXT("Quit"), FOnClicked::CreateUObject(this, &UPauseMenuWidget::OnQuitClicked)) ];

	TSharedRef<SVerticalBox> SettingsPage =
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 28.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("SETTINGS")))
			.Font(TitleFont)
			.ColorAndOpacity(FLinearColor::White)
		]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill).Padding(0.f, 6.f)
		[ MakeMenuButton(TEXT("Layouts"), FOnClicked::CreateUObject(this, &UPauseMenuWidget::OnLayoutsClicked)) ]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Fill).Padding(0.f, 6.f)
		[ MakeMenuButton(TEXT("< Back"), FOnClicked::CreateUObject(this, &UPauseMenuWidget::OnSettingsBackClicked)) ];

	TSharedRef<SVerticalBox> LayoutsPage =
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 20.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("LAYOUTS")))
			.Font(TitleFont)
			.ColorAndOpacity(FLinearColor::White)
		]

		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 18.f, 0.f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("KEYBOARD & MOUSE")))
					.Font(ColumnHeaderFont)
					.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.85f))
				]

				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SAssignNew(KeyboardBindingsColumn, SVerticalBox)
					]
				]
			]

			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("GAMEPAD")))
					.Font(ColumnHeaderFont)
					.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.85f))
				]

				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SAssignNew(GamepadBindingsColumn, SVerticalBox)
					]
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 20.f, 0.f, 0.f)
		[ MakeMenuButton(TEXT("< Back"), FOnClicked::CreateUObject(this, &UPauseMenuWidget::OnLayoutsBackClicked)) ];

	GalleryInstance = CreateWidget<UPhotoGalleryWidget>(GetOwningPlayer(), UPhotoGalleryWidget::StaticClass());
	GalleryInstance->OnCloseRequested.BindUObject(this, &UPauseMenuWidget::OnGalleryClosed);

	return SNew(SOverlay)

		+ SOverlay::Slot()
		[
			MakeFlatColorBox(FLinearColor(0.f, 0.f, 0.f, 0.65f))
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(640.f).HeightOverride(520.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.04f, 0.04f, 0.04f, 0.97f))
				.Padding(FMargin(36.f))
				[
					SAssignNew(Switcher, SWidgetSwitcher)

					+ SWidgetSwitcher::Slot() // MainMenuPageIndex
					[
						MainMenuPage
					]

					+ SWidgetSwitcher::Slot() // GalleryPageIndex
					[
						GalleryInstance->TakeWidget()
					]

					+ SWidgetSwitcher::Slot() // SettingsPageIndex
					[
						SettingsPage
					]

					+ SWidgetSwitcher::Slot() // LayoutsPageIndex
					[
						LayoutsPage
					]
				]
			]
		];
}

void UPauseMenuWidget::RefreshControlsLayout()
{
	if (!KeyboardBindingsColumn.IsValid() || !GamepadBindingsColumn.IsValid())
	{
		return;
	}

	KeyboardBindingsColumn->ClearChildren();
	GamepadBindingsColumn->ClearChildren();

	APhotoSimPlayerController* PC = GetOwningPlayer<APhotoSimPlayerController>();
	if (PC == nullptr)
	{
		return;
	}

	auto MakeBindingRow = [](const FText& ActionName, const FText& KeyName) -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock)
				.Text(ActionName)
				.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.85f))
			]

			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock)
				.Text(KeyName)
				.ColorAndOpacity(FLinearColor(1.f, 0.85f, 0.4f, 1.f))
			];
	};

	for (const UInputMappingContext* Context : PC->GetMappingContextsForControlsDisplay())
	{
		if (Context == nullptr)
		{
			continue;
		}

		for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
		{
			if (Mapping.Action == nullptr)
			{
				continue;
			}

			FString ActionDisplayName = Mapping.Action->GetName();
			ActionDisplayName.RemoveFromStart(TEXT("IA_"));
			const FText ActionName = FText::FromString(ActionDisplayName);
			const FText KeyName = Mapping.Key.GetDisplayName();
			TSharedPtr<SVerticalBox>& Column = Mapping.Key.IsGamepadKey() ? GamepadBindingsColumn : KeyboardBindingsColumn;

			Column->AddSlot().AutoHeight().Padding(0.f, 2.f)
			[
				MakeBindingRow(ActionName, KeyName)
			];
		}
	}
}

FReply UPauseMenuWidget::OnResumeClicked()
{
	OnResumeRequested.ExecuteIfBound();
	return FReply::Handled();
}

FReply UPauseMenuWidget::OnGalleryClicked()
{
	if (GalleryInstance != nullptr)
	{
		GalleryInstance->JumpToLatestPhoto();
	}

	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(GalleryPageIndex);
	}
	return FReply::Handled();
}

void UPauseMenuWidget::OnGalleryClosed()
{
	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(MainMenuPageIndex);
	}
}

FReply UPauseMenuWidget::OnSettingsClicked()
{
	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(SettingsPageIndex);
	}
	return FReply::Handled();
}

FReply UPauseMenuWidget::OnSettingsBackClicked()
{
	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(MainMenuPageIndex);
	}
	return FReply::Handled();
}

FReply UPauseMenuWidget::OnLayoutsClicked()
{
	RefreshControlsLayout();

	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(LayoutsPageIndex);
	}
	return FReply::Handled();
}

FReply UPauseMenuWidget::OnLayoutsBackClicked()
{
	if (Switcher.IsValid())
	{
		Switcher->SetActiveWidgetIndex(SettingsPageIndex);
	}
	return FReply::Handled();
}

FReply UPauseMenuWidget::OnQuitClicked()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
	}
	return FReply::Handled();
}

FReply UPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (Switcher.IsValid() && Switcher->GetActiveWidgetIndex() == GalleryPageIndex && GalleryInstance != nullptr
		&& GalleryInstance->HandleArrowKey(InKeyEvent.GetKey()))
	{
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
