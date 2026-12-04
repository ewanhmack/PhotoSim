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

	// Tag carried by the real actor(s) in the level this objective photographs - the bridge
	// mesh, the village houses, the lake's collision plane, and so on. Set per placed instance.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Area")
	FName SubjectTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective Area")
	bool bShowLabelInGame = false;

	// Called with whatever actor the camera's shutter-time line trace hit. Captures this
	// objective if that actor carries SubjectTag, regardless of where the photographer is
	// standing - the photo's content is what matters, not the location it was taken from.
	bool TryCaptureFromActor(const AActor* HitActor);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
};
