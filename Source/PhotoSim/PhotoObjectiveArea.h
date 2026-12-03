#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PhotoObjectiveArea.generated.h"

class UBoxComponent;
class UTextRenderComponent;
class UPhotoSubjectComponent;

UCLASS()
class PHOTOSIM_API APhotoObjectiveArea : public AActor
{
	GENERATED_BODY()

public:
	APhotoObjectiveArea();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Photo Subject")
	TObjectPtr<UPhotoSubjectComponent> PhotoSubject;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Objective Area")
	TObjectPtr<UBoxComponent> AreaVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Objective Area")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Area")
	float RequiredFacingToleranceDegrees = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Area")
	bool bShowLabelInGame = false;

	bool TryCaptureFrom(const FVector& CandidateLocation, const FVector& CandidateForward);

	UFUNCTION(BlueprintPure, Category = "Objective Area")
	static bool IsPointInsideBoxExtent(const FVector& LocalPoint, const FVector& Extent);

	UFUNCTION(BlueprintPure, Category = "Objective Area")
	static bool IsWithinFacingTolerance(const FVector& CandidateForward, const FVector& RequiredForward, float ToleranceDegrees);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	bool IsLocationInsideArea(const FVector& CandidateLocation) const;
	bool IsLookingInRightDirection(const FVector& CandidateForward) const;
};
