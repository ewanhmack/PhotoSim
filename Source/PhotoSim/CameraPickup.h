#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CameraBodyDefinition.h"
#include "CameraPickup.generated.h"

class UTP_CameraComponent;
class UTP_PickUpComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class APhotoSimCharacter;

UCLASS(Blueprintable, BlueprintType)
class PHOTOSIM_API ACameraPickup : public AActor
{
	GENERATED_BODY()

public:
	ACameraPickup();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UTP_CameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UTP_PickUpComponent> PickupTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera|Model")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera|Model")
	TObjectPtr<UStaticMeshComponent> Screen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera Body")
	FCameraBodyDefinition BodyDefinition;

	static void DropEquippedCamera(APhotoSimCharacter* Character);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ScreenMaterialBase;

	UFUNCTION()
	void HandlePickUp(APhotoSimCharacter* PickUpCharacter);
};
