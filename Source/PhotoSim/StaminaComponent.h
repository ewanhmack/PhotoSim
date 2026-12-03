#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Curves/CurveFloat.h"
#include "StaminaComponent.generated.h"

class UInventoryComponent;

DECLARE_MULTICAST_DELEGATE(FOnExhausted);

UCLASS()
class PHOTOSIM_API UStaminaComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStaminaComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	float MaxStamina = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	float DrainPerSecondSprinting = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	float RegenPerSecond = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	float RegenDelayAfterSprint = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	float MinStaminaToStartSprint = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
	FRuntimeFloatCurve WeightToDrainMultiplierCurve;

	UPROPERTY(BlueprintReadOnly, Category = "Stamina")
	float CurrentStamina;

	bool CanStartSprinting() const;
	void NotifySprintStarted();
	void NotifySprintStopped();
	float GetStaminaFraction() const;

	FOnExhausted OnExhausted;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool bIsSprinting = false;
	float TimeSinceSprintStopped = 0.f;
	TWeakObjectPtr<UInventoryComponent> CachedInventory;
};
