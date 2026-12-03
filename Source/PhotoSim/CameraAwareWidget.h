#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CameraAwareWidget.generated.h"

class UTP_CameraComponent;

UINTERFACE(BlueprintType)
class PHOTOSIM_API UCameraAwareWidget : public UInterface
{
	GENERATED_BODY()
};

class PHOTOSIM_API ICameraAwareWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Camera")
	void SetOwningCamera(UTP_CameraComponent* Camera);
};
