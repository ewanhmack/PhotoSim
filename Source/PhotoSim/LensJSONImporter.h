// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LensDefinition.h"
#include "LensJSONImporter.generated.h"

/**
 * Parses Julien's lens catalog JSON (focal/fstop/focusDistance/weight/prime per entry) into
 * FLensDefinition structs. See ParseFocalRange/ParseFstopRange for the string formats accepted.
 */
UCLASS()
class PHOTOSIM_API ULensJSONImporter : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Lens Import")
	static bool ImportLensesFromFile(const FString& AbsoluteFilePath, TArray<FLensDefinition>& OutLenses, TArray<FString>& OutWarnings);

	UFUNCTION(BlueprintCallable, Category = "Lens Import")
	static bool ImportLensesFromString(const FString& JSONString, TArray<FLensDefinition>& OutLenses, TArray<FString>& OutWarnings);

	/** "24mm" -> Min=Max=24. "14-24mm" -> Min=14, Max=24. False (with a warning appended) if unparseable. */
	static bool ParseFocalRange(const FString& Focal, float& OutMin, float& OutMax);

	/** "f/2.8" -> both ends 2.8. "f/4.5-5.6" -> OutWideAtMin=4.5, OutWideAtMax=5.6. False (with a warning appended) if unparseable. */
	static bool ParseFstopRange(const FString& Fstop, float& OutWideAtMin, float& OutWideAtMax);

	/** The small, fixed set of lens silhouettes the grid inventory draws from - keeps the catalog
	 * recognizable and testable instead of a free-form shape per lens. */
	enum class ELensShapeTemplate : uint8
	{
		Pancake,         // 1x1 - small wide-angle/standard primes
		StandardBlock,   // 2x2 block - standard zooms
		TelephotoBar,    // 1x3 bar - telephoto primes
		TelephotoHood,   // wide hood end narrowing to a thinner barrel - telephoto zooms
		SuperTeleBarrel, // the biggest, hardest to place - 300mm+ super-telephotos
	};

	/** Canonical (unrotated), anchor-relative cells for a named shape template. */
	static TArray<FIntPoint> GetShapeTemplateCells(ELensShapeTemplate Template);

	/**
	 * Picks a shape template from physical size proxies rather than anything stored per catalog
	 * entry: reach (MaxFocalLengthMM - mirrors how ALensPickup::ComputeLengthScaleForFocalLength
	 * already scales the world mesh by the same value) is the primary signal, weight and
	 * prime/zoom break ties at the boundaries.
	 */
	static ELensShapeTemplate ComputeShapeTemplate(float MaxFocalLengthMM, float WeightKG, bool bIsPrime);

	/** Grid-inventory footprint for a lens - the resolved cells for ComputeShapeTemplate's pick. */
	static void ComputeGridFootprint(float MaxFocalLengthMM, float WeightKG, bool bIsPrime, TArray<FIntPoint>& OutShapeCells);
};
