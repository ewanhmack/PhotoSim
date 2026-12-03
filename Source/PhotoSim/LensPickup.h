#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LensDefinition.h"
#include "LensPickup.generated.h"

class UTP_PickUpComponent;
class UStaticMeshComponent;
class USceneComponent;
class APhotoSimCharacter;

UCLASS(Blueprintable, BlueprintType)
class PHOTOSIM_API ALensPickup : public AActor
{
	GENERATED_BODY()

public:
	ALensPickup();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	FLensDefinition LensDefinition;

	UFUNCTION(BlueprintPure, Category = "Lens")
	static float ComputeLengthScaleForFocalLength(float FocalLengthMM);

	static constexpr float MinCatalogFocalLengthMM = 14.f;
	static constexpr float MaxCatalogFocalLengthMM = 400.f;
	static constexpr float MinLengthScale = 0.6f;
	static constexpr float MaxLengthScale = 2.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float NativeMeshScaleCorrection = 100.f;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> LensMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTP_PickUpComponent> PickupTrigger;

	virtual void BeginPlay() override;

	void ApplyVisuals();

	UFUNCTION()
	void HandlePickUp(APhotoSimCharacter* PickUpCharacter);
};
