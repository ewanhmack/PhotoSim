#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ExposureModeToastWidget.generated.h"

UCLASS()
class PHOTOSIM_API UExposureModeToastWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ShowMode(const FText& ModeText);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	FText GetModeText() const { return CurrentModeText; }
	FSlateColor GetTextColor() const;

	FText CurrentModeText;

	float ElapsedTime = -1.f;

	static constexpr float HoldDuration = 1.2f;
	static constexpr float FadeDuration = 0.4f;
};
