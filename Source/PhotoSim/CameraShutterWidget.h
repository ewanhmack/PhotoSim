#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CameraShutterWidget.generated.h"

UCLASS()
class PHOTOSIM_API UCameraShutterWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void PlayShutter();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	FOptionalSize GetBladeHeight() const;

	float ElapsedTime = -1.f;
	FVector2D LastSize = FVector2D::ZeroVector;

	static constexpr float CloseDuration = 0.06f;
	static constexpr float HoldDuration = 0.05f;
	static constexpr float OpenDuration = 0.12f;
};
