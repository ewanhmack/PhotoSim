#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "PhotoSimCharacter.h"
#include "TP_PickUpComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPickUp, APhotoSimCharacter*, PickUpCharacter);

UCLASS(Blueprintable, BlueprintType, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PHOTOSIM_API UTP_PickUpComponent : public USphereComponent
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnPickUp OnPickUp;

	UTP_PickUpComponent();

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void ConsumePickup();
protected:

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// Temporary diagnostic: unconditional throttled heartbeat, so a silent tick (vs. a
	// distance that's unexpectedly large) are distinguishable. Remove with the rest of
	// the [CameraDrop] diagnostics once the pickup bug is found.
	float DiagnosticLogAccumulator = 0.f;
};
