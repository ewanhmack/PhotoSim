#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

inline TSharedRef<SWidget> MakeFlatColorBox(const FLinearColor& Color)
{
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Color);
}

inline TSharedRef<SWidget> MakeMenuButton(const FString& Label, FOnClicked OnClicked)
{
	return SNew(SButton)
		.ButtonStyle(FCoreStyle::Get(), "NoBorder")
		.OnClicked(OnClicked)
		.ContentPadding(FMargin(0.f))
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.08f))
			.Padding(FMargin(28.f, 12.f))
			.HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
				.ColorAndOpacity(FLinearColor::White)
			]
		];
}

inline FVector2D ComputeAspectFitSize(float NativeWidth, float NativeHeight, float MaxWidth, float MaxHeight)
{
	if (NativeWidth <= 0.f || NativeHeight <= 0.f)
	{
		return FVector2D(MaxWidth, MaxHeight);
	}
	const float Scale = FMath::Min(MaxWidth / NativeWidth, MaxHeight / NativeHeight);
	return FVector2D(NativeWidth * Scale, NativeHeight * Scale);
}
