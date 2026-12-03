#pragma once

#include "CoreMinimal.h"

namespace PhotoSim
{

	FIntPoint GetRotatedCanvasSize(FIntPoint SourceSize, float AngleDegrees);

	void RotateImageExpandCanvas(const TArray<FColor>& SrcPixels, FIntPoint SrcSize, float AngleDegrees, const FColor& FillColor, TArray<FColor>& OutPixels, FIntPoint& OutSize);
}
