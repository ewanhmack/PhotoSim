#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LensDefinition.h"
#include "LensJSONImporter.generated.h"

UCLASS()
class PHOTOSIM_API ULensJSONImporter : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Lens Import")
	static bool ImportLensesFromFile(const FString& AbsoluteFilePath, TArray<FLensDefinition>& OutLenses, TArray<FString>& OutWarnings);

	UFUNCTION(BlueprintCallable, Category = "Lens Import")
	static bool ImportLensesFromString(const FString& JSONString, TArray<FLensDefinition>& OutLenses, TArray<FString>& OutWarnings);

	static bool ParseFocalRange(const FString& Focal, float& OutMin, float& OutMax);

	static bool ParseFstopRange(const FString& Fstop, float& OutWideAtMin, float& OutWideAtMax);

	enum class ELensShapeTemplate : uint8
	{
		Pancake,
		StandardBlock,
		TelephotoBar,
		TelephotoHood,
		SuperTeleBarrel,
	};

	static TArray<FIntPoint> GetShapeTemplateCells(ELensShapeTemplate Template);

	static ELensShapeTemplate ComputeShapeTemplate(float MaxFocalLengthMM, float WeightKG, bool bIsPrime);

	static void ComputeGridFootprint(float MaxFocalLengthMM, float WeightKG, bool bIsPrime, TArray<FIntPoint>& OutShapeCells);
};
