#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"
#include "Widgets/Layout/SBorder.h"
#include "Styling/CoreStyle.h"

inline TSharedRef<SWidget> MakeFlatColorBox(const FLinearColor& Color)
{
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Color);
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
