#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Rendering/SlateRenderTransform.h"
#include "Types/SlateStructs.h"
#include "ViewfinderWidget.generated.h"

class UTP_CameraComponent;

UCLASS()
class PHOTOSIM_API UViewfinderWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	void SetOwningCamera(UTP_CameraComponent* InCamera);

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetFocalLengthText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetApertureText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetShutterSpeedText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetISOText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetFocusDistanceText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetExposureModeText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetFilmShotCounterText() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	TSharedRef<SWidget> MakeRuleOfThirdsGrid() const;
	TSharedRef<SWidget> MakeExposureReadout() const;
	TSharedRef<SWidget> MakeFocusBar() const;

	EVisibility GetFilmShotCounterVisibility() const;

	TSharedRef<SWidget> MakeFramingGuides() const;

	TSharedRef<SWidget> MakeFrame() const;

	TSharedRef<SWidget> MakeRotationMask() const;

	TOptional<FSlateRenderTransform> GetFrameRenderTransform() const;

	float GetFrameScale() const;

	FOptionalSize GetFrameWidth() const;
	FOptionalSize GetFrameHeight() const;

	FOptionalSize GetMaskOuterWidth() const;
	FOptionalSize GetMaskOuterHeight() const;

	float GetFocusFraction() const;

	FMargin GetFocusMarkerPadding() const;

	TWeakObjectPtr<UTP_CameraComponent> OwningCamera;

	FVector2D CachedViewportSize = FVector2D(1920.f, 1080.f);
};
