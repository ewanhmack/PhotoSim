#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "LensDefinition.generated.h"

USTRUCT(BlueprintType)
struct FLensDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float MinAperture = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float MaxAperture = 16.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float MinFocalLengthMM = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float MaxFocalLengthMM = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float ZoomStepMM = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float MinFocusDistanceCM = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float WideOpenApertureAtMinFocalLength = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float WideOpenApertureAtMaxFocalLength = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float WeightKG = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	TSoftObjectPtr<UStaticMesh> OverrideMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens|Inventory")
	TArray<FIntPoint> ShapeCells = { FIntPoint(0, 0) };

	bool IsPrime() const { return FMath::IsNearlyEqual(MinFocalLengthMM, MaxFocalLengthMM); }
};
