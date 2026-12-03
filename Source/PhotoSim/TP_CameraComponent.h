#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LensDefinition.h"
#include "CameraBodyDefinition.h"
#include "TP_CameraComponent.generated.h"

class APhotoSimCharacter;
class UInputAction;
class UInputMappingContext;
class UUserWidget;
class UCameraShutterWidget;
class ULensGridInventoryComponent;
class UExposureModeToastWidget;
class UAnimMontage;
class USoundBase;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UStaticMeshComponent;
class UMaterialInterface;
struct FInputActionValue;
struct FPostProcessSettings;

UENUM(BlueprintType)
enum class ECameraExposureMode : uint8
{
	Manual,
	AperturePriority,
	ShutterPriority,
	ISOPriority,
	Auto
};

UCLASS(Blueprintable, BlueprintType, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PHOTOSIM_API UTP_CameraComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UTP_CameraComponent();

	UFUNCTION(BlueprintCallable, Category = "Camera")
	bool AttachCamera(APhotoSimCharacter* TargetCharacter);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ToggleViewfinder();

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void TakePhoto();

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetZoomAlpha() const { return ZoomAlpha; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetFocalLengthMM() const { return FMath::Lerp(MinFocalLengthMM, MaxFocalLengthMM, ZoomAlpha); }

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetAperture() const { return Aperture; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetShutterSpeed() const { return ShutterSpeed; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetISO() const { return ISO; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ConfigureFromBodyDefinition(const FCameraBodyDefinition& InBodyDefinition);

	void SetupLiveViewScreen(UStaticMeshComponent* InScreenMesh, UMaterialInterface* InScreenMaterialBase);

	void SetEquippedPickupClass(TSubclassOf<AActor> InClass) { EquippedPickupClass = InClass; }
	TSubclassOf<AActor> GetEquippedPickupClass() const { return EquippedPickupClass; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Photo")
	FVector LensCaptureOffset = FVector(8.6f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Pose")
	FTransform HipPose;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Pose")
	FTransform ViewfinderPose;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Pose")
	float RaiseInterpSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Zoom")
	float DefaultFOV;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Zoom")
	float ZoomStepMM;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Zoom")
	float SensorWidthMM;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Zoom")
	float MinFocalLengthMM;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Zoom")
	float MaxFocalLengthMM;

	UFUNCTION(BlueprintPure, Category = "Camera|Zoom")
	float GetFOVForFocalLengthMM(float FocalLengthMM) const;

	UPROPERTY(BlueprintReadOnly, Category = "Camera|Roll")
	float CurrentRollDegrees = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Roll")
	float RollStepDegrees = 5.f;

	UFUNCTION(BlueprintPure, Category = "Camera|Roll")
	float GetRollDegrees() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Roll")
	static float GetFrameScaleForRoll(float RollDegrees, FVector2D ViewportSize);

	UFUNCTION(BlueprintCallable, Category = "Camera|Lenses")
	void ToggleLensInventory();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Lenses")
	TSubclassOf<UUserWidget> LensInventoryWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float Aperture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float MinAperture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float MaxAperture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float ApertureStep;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Focus")
	float FocalDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Focus")
	float MinFocusDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Focus")
	float MaxFocusDistance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Focus")
	float FocusStep;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float ShutterSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float MinShutterSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float MaxShutterSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float ShutterSpeedStep;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float MaxMotionBlurAmount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float ISO;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float MinISO;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float MaxISO;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float ISOStep;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float MaxFilmGrainIntensity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float ExposureCompensationEV;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float CaptureExposureCompensationEV = 0.65f;

	UPROPERTY(BlueprintReadOnly, Category = "Camera|Exposure")
	ECameraExposureMode ExposureMode = ECameraExposureMode::Manual;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Exposure")
	float TargetEV;

	UFUNCTION(BlueprintCallable, Category = "Camera|Exposure")
	void CycleExposureMode(int32 Direction = 1);

	UFUNCTION(BlueprintPure, Category = "Camera|Exposure")
	static float ComputeExposureEV(float ApertureFNumber, float ShutterSpeedDenominator, float ISOValue);

	UFUNCTION(BlueprintPure, Category = "Camera|Exposure")
	static float SolveShutterSpeedForEV(float ApertureFNumber, float ISOValue, float TargetEVValue);

	UFUNCTION(BlueprintPure, Category = "Camera|Exposure")
	static float SolveApertureForEV(float ShutterSpeedDenominator, float ISOValue, float TargetEVValue);

	UFUNCTION(BlueprintPure, Category = "Camera|Exposure")
	static float SolveISOForEV(float ApertureFNumber, float ShutterSpeedDenominator, float TargetEVValue);

	UFUNCTION(BlueprintPure, Category = "Camera|Exposure")
	static ECameraExposureMode GetNextExposureMode(ECameraExposureMode Current, int32 Direction);

	UFUNCTION(BlueprintPure, Category = "Camera|Roll")
	static float NormalizeRollDegrees(float Degrees);

	UFUNCTION(BlueprintPure, Category = "Camera|Exposure")
	FText GetExposureModeDisplayText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetApertureText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetShutterSpeedText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetISOText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetFocalLengthText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetFocusDistanceText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	FText GetFilmShotCounterText() const;

	UFUNCTION(BlueprintPure, Category = "Camera|Readout")
	bool IsFilmBody() const { return CurrentBodyDefinition.MediumType == ECameraMediumType::Film; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Feedback")
	TSubclassOf<UUserWidget> ExposureModeToastWidgetClass;

	UPROPERTY(BlueprintReadOnly, Category = "Camera Body")
	FCameraBodyDefinition CurrentBodyDefinition;

	UPROPERTY(BlueprintReadOnly, Category = "Camera Body")
	int32 ShotsTakenOnRoll = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Camera Body")
	bool bRollComplete = false;

	UPROPERTY(BlueprintReadOnly, Category = "Camera Body")
	FGuid CurrentRollId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	bool bRequireViewfinderToShoot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Feedback")
	TObjectPtr<USoundBase> ShutterSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Feedback")
	TObjectPtr<UAnimMontage> PhotoAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Feedback")
	TSubclassOf<UUserWidget> ViewfinderWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Feedback")
	TSubclassOf<UUserWidget> ShutterWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Photo")
	FIntPoint PhotoResolution;

	UPROPERTY(BlueprintReadOnly, Category = "Camera")
	bool bIsAiming;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> CameraMappingContext;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ZoomAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> PhotoAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ApertureModifierAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ShutterSpeedModifierAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ISOModifierAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> FocusModifierAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> OpenLensInventoryAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> RollModifierAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ExposureModeModifierAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> HotbarSlot1Action;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> HotbarSlot2Action;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> HotbarSlot3Action;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> HotbarCycleAction;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ExposureModeTapAction;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void Input_ToggleAim(const FInputActionValue& Value);
	void Input_Zoom(const FInputActionValue& Value);
	void Input_TakePhoto(const FInputActionValue& Value);
	void Input_ApertureModifierStarted(const FInputActionValue& Value);
	void Input_ApertureModifierCompleted(const FInputActionValue& Value);
	void Input_ShutterModifierStarted(const FInputActionValue& Value);
	void Input_ShutterModifierCompleted(const FInputActionValue& Value);
	void Input_ISOModifierStarted(const FInputActionValue& Value);
	void Input_ISOModifierCompleted(const FInputActionValue& Value);
	void Input_FocusModifierStarted(const FInputActionValue& Value);
	void Input_FocusModifierCompleted(const FInputActionValue& Value);
	void Input_OpenLensInventory(const FInputActionValue& Value);
	void Input_RollModifierStarted(const FInputActionValue& Value);
	void Input_RollModifierCompleted(const FInputActionValue& Value);
	void Input_ExposureModeModifierStarted(const FInputActionValue& Value);
	void Input_ExposureModeModifierCompleted(const FInputActionValue& Value);
	void Input_HotbarSlot1(const FInputActionValue& Value);
	void Input_HotbarSlot2(const FInputActionValue& Value);
	void Input_HotbarSlot3(const FInputActionValue& Value);
	void Input_HotbarCycle(const FInputActionValue& Value);
	void Input_ExposureModeTap(const FInputActionValue& Value);

	void ApplyExposureSettings(FPostProcessSettings& PPS, bool bIsSceneCapture = false) const;

	static void ApplyCaptureLumenOverride(FPostProcessSettings& PPS, float SurfaceCacheResolution = 1.f);

	void UpdateAutoFocus();

	void UpdateAutoExposure();

	ULensGridInventoryComponent* GetLensInventory() const;

	void ApplyActiveLensFromInventory();

	void HandleActiveLensChanged(FGuid NewActiveLensId);
	void SetActiveHotbarSlotFromInput(int32 SlotIndex);

private:
	UPROPERTY(Transient)
	TObjectPtr<APhotoSimCharacter> Character;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ViewfinderWidgetInstance;

	UPROPERTY(Transient)
	TObjectPtr<UCameraShutterWidget> ShutterWidgetInstance;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LensInventoryWidgetInstance;

	UPROPERTY(Transient)
	TObjectPtr<UExposureModeToastWidget> ExposureModeToastWidgetInstance;

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> PhotoCapture;

	UPROPERTY(Transient)
	TObjectPtr<USceneCaptureComponent2D> LensCapture;

	TSubclassOf<AActor> EquippedPickupClass;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> LiveViewTarget;

	float ZoomAlpha;

	bool bApertureModifierHeld = false;
	bool bShutterSpeedModifierHeld = false;
	bool bISOModifierHeld = false;
	bool bFocusModifierHeld = false;
	bool bRollModifierHeld = false;
	bool bExposureModeModifierHeld = false;
	bool bIsLensInventoryOpen = false;

	TWeakObjectPtr<AActor> FocusedActor;

	void RefreshCarriedWeight();
	void ShowExposureModeToast();
};
