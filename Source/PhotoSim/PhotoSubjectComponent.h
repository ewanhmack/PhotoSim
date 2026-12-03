#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PhotoSubjectComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnSubjectCaptured);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PHOTOSIM_API UPhotoSubjectComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Photo Subject")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Photo Subject")
	bool bIsCaptured = false;

	bool TryCapture();

	FOnSubjectCaptured OnCaptured;
};
