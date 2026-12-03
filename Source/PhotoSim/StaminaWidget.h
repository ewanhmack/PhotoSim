#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StaminaWidget.generated.h"

class APhotoSimCharacter;

UCLASS()
class PHOTOSIM_API UStaminaWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	void SetOwningCharacter(APhotoSimCharacter* InCharacter);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TOptional<float> GetStaminaPercent() const;
	FSlateColor GetStaminaBarColor() const;
	FText GetCarriedWeightText() const;

	TWeakObjectPtr<APhotoSimCharacter> OwningCharacter;
};
