#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnWeightChanged, float );

UCLASS()
class PHOTOSIM_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void RegisterWeight(UObject* Source, float WeightKG);
	void UnregisterWeight(UObject* Source);

	float GetTotalWeightKG() const;

	FOnWeightChanged OnWeightChanged;

private:
	TMap<TWeakObjectPtr<UObject>, float> WeightContributions;
};
