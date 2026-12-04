#include "TP_CameraComponent.h"
#include "PhotoSimCharacter.h"
#include "ViewfinderWidget.h"
#include "CameraAwareWidget.h"
#include "CameraShutterWidget.h"
#include "ExposureModeToastWidget.h"
#include "PhotoLibrarySubsystem.h"
#include "InventoryComponent.h"
#include "LensGridInventoryComponent.h"
#include "LensGridInventoryWidget.h"
#include "GamepadVirtualCursorComponent.h"
#include "PhotoSimGameMode.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimInstance.h"
#include "Blueprint/UserWidget.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "ImageUtils.h"
#include "ImageRotation.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"

float UTP_CameraComponent::ComputeExposureEV(float ApertureFNumber, float ShutterSpeedDenominator, float ISOValue)
{
	return FMath::Log2(FMath::Square(ApertureFNumber) * ShutterSpeedDenominator) - FMath::Log2(ISOValue / 100.f);
}

float UTP_CameraComponent::SolveShutterSpeedForEV(float ApertureFNumber, float ISOValue, float TargetEVValue)
{
	return FMath::Pow(2.f, TargetEVValue) * (ISOValue / 100.f) / FMath::Square(ApertureFNumber);
}

float UTP_CameraComponent::SolveApertureForEV(float ShutterSpeedDenominator, float ISOValue, float TargetEVValue)
{
	return FMath::Sqrt(FMath::Pow(2.f, TargetEVValue) * (ISOValue / 100.f) / FMath::Max(ShutterSpeedDenominator, KINDA_SMALL_NUMBER));
}

float UTP_CameraComponent::SolveISOForEV(float ApertureFNumber, float ShutterSpeedDenominator, float TargetEVValue)
{
	return 100.f * FMath::Square(ApertureFNumber) * ShutterSpeedDenominator / FMath::Pow(2.f, TargetEVValue);
}

ECameraExposureMode UTP_CameraComponent::GetNextExposureMode(ECameraExposureMode Current, int32 Direction)
{
	static const ECameraExposureMode Order[] = {
		ECameraExposureMode::Manual,
		ECameraExposureMode::AperturePriority,
		ECameraExposureMode::ShutterPriority,
		ECameraExposureMode::ISOPriority,
		ECameraExposureMode::Auto
	};
	constexpr int32 NumModes = UE_ARRAY_COUNT(Order);

	int32 CurrentIndex = 0;
	for (int32 Index = 0; Index < NumModes; ++Index)
	{
		if (Order[Index] == Current)
		{
			CurrentIndex = Index;
			break;
		}
	}

	const int32 NewIndex = ((CurrentIndex + Direction) % NumModes + NumModes) % NumModes;
	return Order[NewIndex];
}

float UTP_CameraComponent::NormalizeRollDegrees(float Degrees)
{
	float Wrapped = FMath::Fmod(Degrees, 360.f);
	if (Wrapped < 0.f)
	{
		Wrapped += 360.f;
	}
	return Wrapped;
}

UTP_CameraComponent::UTP_CameraComponent()
	: Character(nullptr)
	, ZoomAlpha(0.f)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	bIsAiming = false;
	RaiseInterpSpeed = 12.f;
	DefaultFOV = 90.f;
	SensorWidthMM = 36.f;
	bRequireViewfinderToShoot = true;
	PhotoResolution = FIntPoint(640, 360);

	Aperture = 4.f;
	MinAperture = 1.4f;
	MaxAperture = 16.f;
	ApertureStep = 0.2f;

	FocalDistance = 300.f;
	MaxFocusDistance = 50000.f;
	FocusStep = 50.f;

	ShutterSpeed = 125.f;
	MinShutterSpeed = 15.f;
	MaxShutterSpeed = 2000.f;
	ShutterSpeedStep = 25.f;
	MaxMotionBlurAmount = 1.f;

	ISO = 100.f;
	MinISO = 100.f;
	MaxISO = 3200.f;
	ISOStep = 100.f;
	MaxFilmGrainIntensity = 1.f;

	ExposureCompensationEV = 0.f;

	TargetEV = ComputeExposureEV(Aperture, ShutterSpeed, ISO);

	HipPose = FTransform(FRotator(0.f, 0.f, 0.f), FVector(25.f, 15.f, -10.f));

	ViewfinderPose = FTransform(FRotator(0.f, 0.f, 0.f), FVector(-5.f, 0.f, 0.f));

	static ConstructorHelpers::FObjectFinder<UInputAction> AimActionAsset(TEXT("/Game/PhotoSim/Input/IA_AimCamera.IA_AimCamera"));
	static ConstructorHelpers::FObjectFinder<UInputAction> ZoomActionAsset(TEXT("/Game/PhotoSim/Input/IA_ZoomCamera.IA_ZoomCamera"));
	static ConstructorHelpers::FObjectFinder<UInputAction> PhotoActionAsset(TEXT("/Game/PhotoSim/Input/IA_TakePhoto.IA_TakePhoto"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> CameraMappingContextAsset(TEXT("/Game/PhotoSim/Input/IMC_Camera.IMC_Camera"));
	static ConstructorHelpers::FObjectFinder<UInputAction> ApertureModifierActionAsset(TEXT("/Game/PhotoSim/Input/IA_ApertureModifier.IA_ApertureModifier"));
	static ConstructorHelpers::FObjectFinder<UInputAction> ShutterSpeedModifierActionAsset(TEXT("/Game/PhotoSim/Input/IA_ShutterModifier.IA_ShutterModifier"));
	static ConstructorHelpers::FObjectFinder<UInputAction> ISOModifierActionAsset(TEXT("/Game/PhotoSim/Input/IA_ISOModifier.IA_ISOModifier"));
	static ConstructorHelpers::FObjectFinder<UInputAction> FocusModifierActionAsset(TEXT("/Game/PhotoSim/Input/IA_FocusModifier.IA_FocusModifier"));
	static ConstructorHelpers::FObjectFinder<UInputAction> OpenLensInventoryActionAsset(TEXT("/Game/PhotoSim/Input/IA_OpenLensInventory.IA_OpenLensInventory"));
	static ConstructorHelpers::FObjectFinder<UInputAction> RollModifierActionAsset(TEXT("/Game/PhotoSim/Input/IA_RollCameraModifier.IA_RollCameraModifier"));
	static ConstructorHelpers::FObjectFinder<UInputAction> ExposureModeModifierActionAsset(TEXT("/Game/PhotoSim/Input/IA_ExposureModeModifier.IA_ExposureModeModifier"));

	static ConstructorHelpers::FObjectFinder<UInputAction> HotbarSlot1ActionAsset(TEXT("/Game/PhotoSim/Input/IA_HotbarSlot1.IA_HotbarSlot1"));
	static ConstructorHelpers::FObjectFinder<UInputAction> HotbarSlot2ActionAsset(TEXT("/Game/PhotoSim/Input/IA_HotbarSlot2.IA_HotbarSlot2"));
	static ConstructorHelpers::FObjectFinder<UInputAction> HotbarSlot3ActionAsset(TEXT("/Game/PhotoSim/Input/IA_HotbarSlot3.IA_HotbarSlot3"));

	static ConstructorHelpers::FObjectFinder<UInputAction> HotbarCycleActionAsset(TEXT("/Game/PhotoSim/Input/IA_HotbarCycle.IA_HotbarCycle"));
	static ConstructorHelpers::FObjectFinder<UInputAction> ExposureModeTapActionAsset(TEXT("/Game/PhotoSim/Input/IA_ExposureModeTap.IA_ExposureModeTap"));

	AimAction = AimActionAsset.Object;
	ZoomAction = ZoomActionAsset.Object;
	PhotoAction = PhotoActionAsset.Object;
	CameraMappingContext = CameraMappingContextAsset.Object;
	ApertureModifierAction = ApertureModifierActionAsset.Object;
	ShutterSpeedModifierAction = ShutterSpeedModifierActionAsset.Object;
	ISOModifierAction = ISOModifierActionAsset.Object;
	FocusModifierAction = FocusModifierActionAsset.Object;
	OpenLensInventoryAction = OpenLensInventoryActionAsset.Object;
	RollModifierAction = RollModifierActionAsset.Object;
	ExposureModeModifierAction = ExposureModeModifierActionAsset.Object;
	HotbarSlot1Action = HotbarSlot1ActionAsset.Object;
	HotbarSlot2Action = HotbarSlot2ActionAsset.Object;
	HotbarSlot3Action = HotbarSlot3ActionAsset.Object;
	HotbarCycleAction = HotbarCycleActionAsset.Object;
	ExposureModeTapAction = ExposureModeTapActionAsset.Object;

}

bool UTP_CameraComponent::AttachCamera(APhotoSimCharacter* TargetCharacter)
{
	Character = TargetCharacter;

	if (Character == nullptr || Character->GetInstanceComponents().FindItemByClass<UTP_CameraComponent>())
	{
		return false;
	}

	Rename(nullptr, Character);

	FAttachmentTransformRules AttachmentRules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::KeepRelative, true);
	AttachToComponent(Character->GetFirstPersonCameraComponent(), AttachmentRules);
	SetRelativeLocationAndRotation(HipPose.GetLocation(), HipPose.GetRotation());

	Character->AddInstanceComponent(this);
	RefreshCarriedWeight();

	if (APlayerController* PlayerController = Cast<APlayerController>(Character->GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(CameraMappingContext, 1);
		}

		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerController->InputComponent))
		{
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_ToggleAim);
			EnhancedInputComponent->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &UTP_CameraComponent::Input_Zoom);
			EnhancedInputComponent->BindAction(PhotoAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_TakePhoto);

			EnhancedInputComponent->BindAction(ApertureModifierAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_ApertureModifierStarted);
			EnhancedInputComponent->BindAction(ApertureModifierAction, ETriggerEvent::Completed, this, &UTP_CameraComponent::Input_ApertureModifierCompleted);
			EnhancedInputComponent->BindAction(ShutterSpeedModifierAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_ShutterModifierStarted);
			EnhancedInputComponent->BindAction(ShutterSpeedModifierAction, ETriggerEvent::Completed, this, &UTP_CameraComponent::Input_ShutterModifierCompleted);
			EnhancedInputComponent->BindAction(ISOModifierAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_ISOModifierStarted);
			EnhancedInputComponent->BindAction(ISOModifierAction, ETriggerEvent::Completed, this, &UTP_CameraComponent::Input_ISOModifierCompleted);
			EnhancedInputComponent->BindAction(FocusModifierAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_FocusModifierStarted);
			EnhancedInputComponent->BindAction(FocusModifierAction, ETriggerEvent::Completed, this, &UTP_CameraComponent::Input_FocusModifierCompleted);
			EnhancedInputComponent->BindAction(OpenLensInventoryAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_OpenLensInventory);

			if (RollModifierAction != nullptr)
			{
				EnhancedInputComponent->BindAction(RollModifierAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_RollModifierStarted);
				EnhancedInputComponent->BindAction(RollModifierAction, ETriggerEvent::Completed, this, &UTP_CameraComponent::Input_RollModifierCompleted);
			}
			if (ExposureModeModifierAction != nullptr)
			{
				EnhancedInputComponent->BindAction(ExposureModeModifierAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_ExposureModeModifierStarted);
				EnhancedInputComponent->BindAction(ExposureModeModifierAction, ETriggerEvent::Completed, this, &UTP_CameraComponent::Input_ExposureModeModifierCompleted);
			}
			if (HotbarSlot1Action != nullptr)
			{
				EnhancedInputComponent->BindAction(HotbarSlot1Action, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_HotbarSlot1);
			}
			if (HotbarSlot2Action != nullptr)
			{
				EnhancedInputComponent->BindAction(HotbarSlot2Action, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_HotbarSlot2);
			}
			if (HotbarSlot3Action != nullptr)
			{
				EnhancedInputComponent->BindAction(HotbarSlot3Action, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_HotbarSlot3);
			}
			if (HotbarCycleAction != nullptr)
			{
				EnhancedInputComponent->BindAction(HotbarCycleAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_HotbarCycle);
			}
			if (ExposureModeTapAction != nullptr)
			{
				EnhancedInputComponent->BindAction(ExposureModeTapAction, ETriggerEvent::Started, this, &UTP_CameraComponent::Input_ExposureModeTap);
			}
		}
	}

	if (ULensGridInventoryComponent* LensInventory = GetLensInventory())
	{
		LensInventory->OnActiveLensChanged.AddUObject(this, &UTP_CameraComponent::HandleActiveLensChanged);
		ApplyActiveLensFromInventory();
	}

	SetComponentTickEnabled(true);

	if (PhotoCapture == nullptr)
	{
		if (UCameraComponent* PlayerCamera = Character->GetFirstPersonCameraComponent())
		{
			PhotoCapture = NewObject<USceneCaptureComponent2D>(Character, TEXT("PhotoCapture"));
			PhotoCapture->SetupAttachment(PlayerCamera);

			PhotoCapture->bCaptureEveryFrame = false;
			PhotoCapture->bCaptureOnMovement = false;

			PhotoCapture->bAlwaysPersistRenderingState = true;
			PhotoCapture->CaptureSource = SCS_FinalColorLDR;
			PhotoCapture->PostProcessBlendWeight = 1.f;
			ApplyExposureSettings(PhotoCapture->PostProcessSettings,  true);
			ApplyCaptureLumenOverride(PhotoCapture->PostProcessSettings);

			UTextureRenderTarget2D* CaptureTarget = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
			CaptureTarget->RenderTargetFormat = RTF_RGBA8_SRGB;
			CaptureTarget->InitAutoFormat(PhotoResolution.X, PhotoResolution.Y);
			CaptureTarget->UpdateResourceImmediate(true);
			PhotoCapture->TextureTarget = CaptureTarget;

			PhotoCapture->RegisterComponent();
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[Camera] Attached to %s and bound Aim/Zoom/Photo input."), *Character->GetName());

	return true;
}

void UTP_CameraComponent::ConfigureFromBodyDefinition(const FCameraBodyDefinition& InBodyDefinition)
{
	CurrentBodyDefinition = InBodyDefinition;
	SensorWidthMM = InBodyDefinition.SensorWidthMM;

	ShotsTakenOnRoll = 0;
	bRollComplete = false;
	CurrentRollId = InBodyDefinition.MediumType == ECameraMediumType::Film ? FGuid::NewGuid() : FGuid();

	RefreshCarriedWeight();

	// Temporary diagnostic: confirm the medium type actually landed on this component, not just
	// on the pickup's BodyDefinition that was passed in - item 2's missing shot counter traces
	// back to one of these two spots. Remove once the counter is confirmed showing.
	UE_LOG(LogTemp, Warning, TEXT("[FilmCounter] ConfigureFromBodyDefinition on %s - InBodyDefinition.MediumType=%s, CurrentBodyDefinition.MediumType=%s"),
		*GetOwner()->GetName(),
		InBodyDefinition.MediumType == ECameraMediumType::Film ? TEXT("Film") : TEXT("Digital"),
		CurrentBodyDefinition.MediumType == ECameraMediumType::Film ? TEXT("Film") : TEXT("Digital"));

	UE_LOG(LogTemp, Log, TEXT("[Camera] Configured body: %s"), *InBodyDefinition.Name.ToString());
}

void UTP_CameraComponent::RefreshCarriedWeight()
{

	if (Character == nullptr)
	{
		return;
	}

	if (UInventoryComponent* Inventory = Character->GetInventoryComponent())
	{
		Inventory->RegisterWeight(this, CurrentBodyDefinition.WeightKG);
	}
}

void UTP_CameraComponent::SetupLiveViewScreen(UStaticMeshComponent* InScreenMesh, UMaterialInterface* InScreenMaterialBase)
{
	if (InScreenMesh == nullptr || InScreenMaterialBase == nullptr || Character == nullptr || LensCapture != nullptr)
	{
		return;
	}

	LensCapture = NewObject<USceneCaptureComponent2D>(Character, TEXT("LensCapture"));
	LensCapture->SetupAttachment(this);

	const FVector ThisScale = GetComponentScale();
	const FVector SafeScale(FMath::Max(ThisScale.X, KINDA_SMALL_NUMBER), FMath::Max(ThisScale.Y, KINDA_SMALL_NUMBER), FMath::Max(ThisScale.Z, KINDA_SMALL_NUMBER));
	LensCapture->SetRelativeLocation(LensCaptureOffset / SafeScale);
	LensCapture->bCaptureEveryFrame = true;
	LensCapture->bCaptureOnMovement = false;
	LensCapture->bAlwaysPersistRenderingState = true;
	LensCapture->CaptureSource = SCS_FinalColorLDR;
	LensCapture->FOVAngle = GetFOVForFocalLengthMM(GetFocalLengthMM());
	LensCapture->PostProcessBlendWeight = 1.f;
	ApplyExposureSettings(LensCapture->PostProcessSettings,  true);
	ApplyCaptureLumenOverride(LensCapture->PostProcessSettings, 0.5f);
	LensCapture->RegisterComponent();

	LiveViewTarget = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
	LiveViewTarget->RenderTargetFormat = RTF_RGBA8_SRGB;
	LiveViewTarget->InitAutoFormat(256, 144);
	LiveViewTarget->UpdateResourceImmediate(true);
	LensCapture->TextureTarget = LiveViewTarget;

	UMaterialInstanceDynamic* ScreenMID = UMaterialInstanceDynamic::Create(InScreenMaterialBase, this);
	ScreenMID->SetTextureParameterValue(TEXT("ScreenTexture"), LiveViewTarget);
	InScreenMesh->SetMaterial(0, ScreenMID);
}

void UTP_CameraComponent::ToggleViewfinder()
{
	bIsAiming = !bIsAiming;

	UE_LOG(LogTemp, Log, TEXT("[Camera] Viewfinder %s"), bIsAiming ? TEXT("raised") : TEXT("lowered"));

	for (USceneComponent* Child : GetAttachChildren())
	{
		if (UPrimitiveComponent* ChildPrimitive = Cast<UPrimitiveComponent>(Child))
		{
			ChildPrimitive->SetVisibility(!bIsAiming);
		}
	}

	if (bIsAiming)
	{
		TSubclassOf<UUserWidget> WidgetClass = ViewfinderWidgetClass;
		if (WidgetClass == nullptr)
		{
			WidgetClass = UViewfinderWidget::StaticClass();
		}

		APlayerController* PlayerController = Character != nullptr ? Cast<APlayerController>(Character->GetController()) : nullptr;
		if (PlayerController != nullptr && ViewfinderWidgetInstance == nullptr)
		{
			ViewfinderWidgetInstance = CreateWidget<UUserWidget>(PlayerController, WidgetClass);
			if (ViewfinderWidgetInstance != nullptr)
			{
				if (UViewfinderWidget* Viewfinder = Cast<UViewfinderWidget>(ViewfinderWidgetInstance))
				{
					Viewfinder->SetOwningCamera(this);
				}
				else if (ViewfinderWidgetInstance->GetClass()->ImplementsInterface(UCameraAwareWidget::StaticClass()))
				{

					ICameraAwareWidget::Execute_SetOwningCamera(ViewfinderWidgetInstance, this);
				}
				ViewfinderWidgetInstance->AddToViewport();
			}

			// Temporary diagnostic: confirm IsFilmBody() at the exact moment the viewfinder is
			// raised, where GetFilmShotCounterVisibility reads it. Remove with the rest of the
			// [FilmCounter] diagnostics once the counter is confirmed showing.
			UE_LOG(LogTemp, Warning, TEXT("[FilmCounter] ToggleViewfinder raised on %s - IsFilmBody()=%s, ViewfinderWidgetInstance class=%s"),
				*GetOwner()->GetName(),
				IsFilmBody() ? TEXT("true") : TEXT("false"),
				ViewfinderWidgetInstance != nullptr ? *ViewfinderWidgetInstance->GetClass()->GetName() : TEXT("NULL"));
		}
	}
	else if (ViewfinderWidgetInstance != nullptr)
	{
		ViewfinderWidgetInstance->RemoveFromParent();
		ViewfinderWidgetInstance = nullptr;
	}
}

float UTP_CameraComponent::GetFOVForFocalLengthMM(float FocalLengthMM) const
{
	const float HalfSensor = SensorWidthMM * 0.5f;
	const float HalfFOVRadians = FMath::Atan(HalfSensor / FMath::Max(FocalLengthMM, 1.f));
	return FMath::RadiansToDegrees(HalfFOVRadians) * 2.f;
}

float UTP_CameraComponent::GetRollDegrees() const
{
	return CurrentRollDegrees;
}

float UTP_CameraComponent::GetFrameScaleForRoll(float RollDegrees, FVector2D ViewportSize)
{
	const float W = ViewportSize.X;
	const float H = ViewportSize.Y;
	if (W <= 0.f || H <= 0.f)
	{
		return 1.f;
	}

	const float CosTheta = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(RollDegrees)));
	const float SinTheta = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(RollDegrees)));

	const float ScaleForWidth = W / (W * CosTheta + H * SinTheta);
	const float ScaleForHeight = H / (H * CosTheta + W * SinTheta);
	return FMath::Min(ScaleForWidth, ScaleForHeight);
}

ULensGridInventoryComponent* UTP_CameraComponent::GetLensInventory() const
{
	return Character != nullptr ? Character->GetLensInventoryComponent() : nullptr;
}

void UTP_CameraComponent::ApplyActiveLensFromInventory()
{
	ULensGridInventoryComponent* LensInventory = GetLensInventory();
	if (LensInventory == nullptr)
	{
		return;
	}

	const FGuid ActiveLensId = LensInventory->GetHotbarSlot(LensInventory->GetActiveHotbarSlotIndex());
	const FLensDefinition* Lens = LensInventory->FindDefinition(ActiveLensId);
	if (Lens == nullptr)
	{

		return;
	}

	MinAperture = Lens->MinAperture;
	MaxAperture = Lens->MaxAperture;
	MinFocalLengthMM = Lens->MinFocalLengthMM;
	MaxFocalLengthMM = Lens->MaxFocalLengthMM;
	ZoomStepMM = Lens->ZoomStepMM;
	MinFocusDistance = Lens->MinFocusDistanceCM;

	Aperture = FMath::Clamp(Aperture, MinAperture, MaxAperture);
	FocalDistance = FMath::Clamp(FocalDistance, MinFocusDistance, MaxFocusDistance);
	ZoomAlpha = 0.f;

	UE_LOG(LogTemp, Log, TEXT("[Camera] Active lens: %s"), *Lens->Name.ToString());
}

void UTP_CameraComponent::HandleActiveLensChanged(FGuid NewActiveLensId)
{
	ApplyActiveLensFromInventory();
}

void UTP_CameraComponent::SetActiveHotbarSlotFromInput(int32 SlotIndex)
{
	if (ULensGridInventoryComponent* LensInventory = GetLensInventory())
	{
		LensInventory->SetActiveHotbarSlot(SlotIndex);
	}
}

void UTP_CameraComponent::Input_HotbarSlot1(const FInputActionValue& Value) { SetActiveHotbarSlotFromInput(0); }
void UTP_CameraComponent::Input_HotbarSlot2(const FInputActionValue& Value) { SetActiveHotbarSlotFromInput(1); }
void UTP_CameraComponent::Input_HotbarSlot3(const FInputActionValue& Value) { SetActiveHotbarSlotFromInput(2); }

void UTP_CameraComponent::Input_HotbarCycle(const FInputActionValue& Value)
{
	ULensGridInventoryComponent* LensInventory = GetLensInventory();
	if (LensInventory == nullptr)
	{
		return;
	}

	const int32 Direction = Value.Get<float>() > 0.f ? 1 : -1;
	const int32 NumSlots = ULensGridInventoryComponent::NumHotbarSlots;
	const int32 NextSlot = (LensInventory->GetActiveHotbarSlotIndex() + Direction + NumSlots) % NumSlots;
	LensInventory->SetActiveHotbarSlot(NextSlot);
}

void UTP_CameraComponent::Input_ExposureModeTap(const FInputActionValue& Value)
{
	CycleExposureMode(1);
}

void UTP_CameraComponent::ToggleLensInventory()
{
	if (Character == nullptr)
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(Character->GetController());
	if (PlayerController == nullptr)
	{
		return;
	}

	if (!bIsLensInventoryOpen && bIsAiming)
	{
		ToggleViewfinder();
	}

	bIsLensInventoryOpen = !bIsLensInventoryOpen;

	if (bIsLensInventoryOpen)
	{
		TSubclassOf<UUserWidget> WidgetClass = LensInventoryWidgetClass;
		if (WidgetClass == nullptr)
		{
			WidgetClass = ULensGridInventoryWidget::StaticClass();
		}

		if (LensInventoryWidgetInstance == nullptr)
		{
			LensInventoryWidgetInstance = CreateWidget<UUserWidget>(PlayerController, WidgetClass);
			if (ULensGridInventoryWidget* LensInventoryWidget = Cast<ULensGridInventoryWidget>(LensInventoryWidgetInstance))
			{
				LensInventoryWidget->SetOwningCharacter(Character);
			}
		}

		if (LensInventoryWidgetInstance != nullptr)
		{
			LensInventoryWidgetInstance->AddToViewport(150);
			PlayerController->SetShowMouseCursor(true);

			PlayerController->SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(LensInventoryWidgetInstance->TakeWidget()).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));

			if (UGamepadVirtualCursorComponent* GamepadCursor = PlayerController->FindComponentByClass<UGamepadVirtualCursorComponent>())
			{
				GamepadCursor->EnableVirtualCursor();
			}
		}
	}
	else
	{
		if (LensInventoryWidgetInstance != nullptr)
		{
			LensInventoryWidgetInstance->RemoveFromParent();
		}
		PlayerController->SetShowMouseCursor(false);
		PlayerController->SetInputMode(FInputModeGameOnly());

		if (UGamepadVirtualCursorComponent* GamepadCursor = PlayerController->FindComponentByClass<UGamepadVirtualCursorComponent>())
		{
			GamepadCursor->DisableVirtualCursor();
		}
	}
}

void UTP_CameraComponent::CycleExposureMode(int32 Direction)
{
	ExposureMode = GetNextExposureMode(ExposureMode, Direction);

	if (ExposureMode != ECameraExposureMode::Manual)
	{
		TargetEV = ComputeExposureEV(Aperture, ShutterSpeed, ISO);
	}

	ShowExposureModeToast();
	UE_LOG(LogTemp, Log, TEXT("[Camera] Exposure mode: %s"), *GetExposureModeDisplayText().ToString());
}

FText UTP_CameraComponent::GetExposureModeDisplayText() const
{
	switch (ExposureMode)
	{
	case ECameraExposureMode::Manual: return FText::FromString(TEXT("MANUAL"));
	case ECameraExposureMode::AperturePriority: return FText::FromString(TEXT("APERTURE PRIORITY"));
	case ECameraExposureMode::ShutterPriority: return FText::FromString(TEXT("SHUTTER PRIORITY"));
	case ECameraExposureMode::ISOPriority: return FText::FromString(TEXT("ISO PRIORITY"));
	case ECameraExposureMode::Auto: return FText::FromString(TEXT("AUTO"));
	default: return FText::GetEmpty();
	}
}

FText UTP_CameraComponent::GetApertureText() const
{
	return FText::FromString(FString::Printf(TEXT("f/%.1f"), Aperture));
}

FText UTP_CameraComponent::GetShutterSpeedText() const
{
	return FText::FromString(FString::Printf(TEXT("1/%d"), FMath::RoundToInt(ShutterSpeed)));
}

FText UTP_CameraComponent::GetISOText() const
{
	return FText::FromString(FString::Printf(TEXT("ISO %d"), FMath::RoundToInt(ISO)));
}

FText UTP_CameraComponent::GetFocalLengthText() const
{
	return FText::FromString(FString::Printf(TEXT("%dmm"), FMath::RoundToInt(GetFocalLengthMM())));
}

FText UTP_CameraComponent::GetFocusDistanceText() const
{
	if (FocalDistance >= MaxFocusDistance - 1.f)
	{
		return FText::FromString(TEXT("∞"));
	}

	const float Meters = FocalDistance / 100.f;
	if (Meters >= 1000.f)
	{
		return FText::FromString(FString::Printf(TEXT("%.1fkm"), Meters / 1000.f));
	}
	if (Meters >= 10.f)
	{
		return FText::FromString(FString::Printf(TEXT("%.0fm"), Meters));
	}
	return FText::FromString(FString::Printf(TEXT("%.1fm"), Meters));
}

FText UTP_CameraComponent::GetFilmShotCounterText() const
{
	if (CurrentBodyDefinition.MediumType != ECameraMediumType::Film)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("Shot %d/%d"), ShotsTakenOnRoll, CurrentBodyDefinition.FilmRollCapacity));
}

void UTP_CameraComponent::ShowExposureModeToast()
{
	APlayerController* PlayerController = Character != nullptr ? Cast<APlayerController>(Character->GetController()) : nullptr;
	if (PlayerController == nullptr)
	{
		return;
	}

	if (ExposureModeToastWidgetInstance == nullptr)
	{
		TSubclassOf<UUserWidget> WidgetClass = ExposureModeToastWidgetClass;
		if (WidgetClass == nullptr)
		{
			WidgetClass = UExposureModeToastWidget::StaticClass();
		}

		UUserWidget* NewWidget = CreateWidget<UUserWidget>(PlayerController, WidgetClass);
		ExposureModeToastWidgetInstance = Cast<UExposureModeToastWidget>(NewWidget);
		if (ExposureModeToastWidgetInstance != nullptr)
		{
			ExposureModeToastWidgetInstance->AddToViewport(90);
		}
	}

	if (ExposureModeToastWidgetInstance != nullptr)
	{
		ExposureModeToastWidgetInstance->ShowMode(GetExposureModeDisplayText());
	}
}

void UTP_CameraComponent::TakePhoto()
{
	if (Character == nullptr || (bRequireViewfinderToShoot && !bIsAiming))
	{
		return;
	}

	if (CurrentBodyDefinition.MediumType == ECameraMediumType::Film && ShotsTakenOnRoll >= CurrentBodyDefinition.FilmRollCapacity)
	{
		UE_LOG(LogTemp, Log, TEXT("[Camera] Film roll is full (%d/%d) - develop it before shooting again."), ShotsTakenOnRoll, CurrentBodyDefinition.FilmRollCapacity);
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(Character->GetController());
	if (PlayerController == nullptr)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[Camera] Photo taken."));

	if (APhotoSimGameMode* PhotoGameMode = GetWorld()->GetAuthGameMode<APhotoSimGameMode>())
	{
		PhotoGameMode->TryCaptureObjectiveFromActor(GetFocusedActor());
	}

	if (ShutterSound != nullptr)
	{
		UGameplayStatics::PlaySound2D(this, ShutterSound);
	}

	if (PlayerController->PlayerCameraManager != nullptr)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.12f, FLinearColor::White, false, true);
	}

	TSubclassOf<UUserWidget> WidgetClass = ShutterWidgetClass;
	if (WidgetClass == nullptr)
	{
		WidgetClass = UCameraShutterWidget::StaticClass();
	}
	if (ShutterWidgetInstance == nullptr)
	{
		UUserWidget* NewWidget = CreateWidget<UUserWidget>(PlayerController, WidgetClass);
		ShutterWidgetInstance = Cast<UCameraShutterWidget>(NewWidget);
		if (ShutterWidgetInstance != nullptr)
		{
			ShutterWidgetInstance->AddToViewport(100);
		}
	}
	if (ShutterWidgetInstance != nullptr)
	{
		ShutterWidgetInstance->PlayShutter();
	}

	if (PhotoAnimation != nullptr)
	{
		if (UAnimInstance* AnimInstance = Character->GetMesh1P()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(PhotoAnimation, 1.f);
		}
	}

	if (PhotoCapture != nullptr && PhotoCapture->TextureTarget != nullptr)
	{
		if (UCameraComponent* PlayerCamera = Character->GetFirstPersonCameraComponent())
		{
			PhotoCapture->FOVAngle = PlayerCamera->FieldOfView;
		}
		ApplyExposureSettings(PhotoCapture->PostProcessSettings,  true);

		PhotoCapture->SetRelativeRotation(FRotator(0.f, 0.f, CurrentRollDegrees));

		PhotoCapture->CaptureScene();

		UTextureRenderTarget2D* Snapshot = PhotoCapture->TextureTarget;
		TArray<FColor> CapturedPixels;
		Snapshot->GameThread_GetRenderTargetResource()->ReadPixels(CapturedPixels);

		TArray<FColor> RotatedPixels;
		FIntPoint RotatedSize;
		PhotoSim::RotateImageExpandCanvas(CapturedPixels, PhotoResolution, CurrentRollDegrees, FColor::Black, RotatedPixels, RotatedSize);

		UTexture2D* Photo = FImageUtils::CreateTexture2DFromImage(FImageView(RotatedPixels.GetData(), RotatedSize.X, RotatedSize.Y, EGammaSpace::sRGB));

		FPhotoMetadata Metadata;
		Metadata.Aperture = Aperture;
		Metadata.ShutterSpeed = ShutterSpeed;
		Metadata.ISO = ISO;
		Metadata.FocalLengthMM = GetFocalLengthMM();
		Metadata.CameraBodyName = CurrentBodyDefinition.Name.ToString();
		Metadata.Timestamp = FDateTime::Now();

		if (UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(this))
		{
			if (UPhotoLibrarySubsystem* Library = GameInstance->GetSubsystem<UPhotoLibrarySubsystem>())
			{
				if (CurrentBodyDefinition.MediumType == ECameraMediumType::Film)
				{

					Library->AddPendingFilmShot(CurrentRollId, Photo, Metadata);
					++ShotsTakenOnRoll;
					if (ShotsTakenOnRoll >= CurrentBodyDefinition.FilmRollCapacity)
					{
						Library->DevelopRoll(CurrentRollId);
						bRollComplete = true;
					}
				}
				else
				{
					Library->AddPhoto(Photo, Metadata);
				}
			}
		}

		const FString PhotoDir = FPaths::ProjectSavedDir() / TEXT("Photos");
		IFileManager::Get().MakeDirectory(*PhotoDir, true);
		const FString FilePath = PhotoDir / FString::Printf(TEXT("Photo_%s.png"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));

		TArray64<uint8> PNGBytes;
		FImageUtils::PNGCompressImageArray(RotatedSize.X, RotatedSize.Y, RotatedPixels, PNGBytes);
		if (FArchive* FileWriter = IFileManager::Get().CreateFileWriter(*FilePath))
		{
			FileWriter->Serialize(PNGBytes.GetData(), PNGBytes.Num());
			FileWriter->Close();
			delete FileWriter;
		}
	}
}

void UTP_CameraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (Character == nullptr)
	{
		return;
	}

	// Roll only affects the captured photo (PhotoCapture's own rotation, below) - the held model
	// tracks hip/viewfinder pose with no roll baked in. Compounding roll onto this pose used to
	// rotate the held camera around the wrong axis once the mesh-alignment yaw was factored in,
	// which read as the camera swinging forward and back instead of tilting in place.
	const FTransform BasePose = bIsAiming ? ViewfinderPose : HipPose;

	const FVector NewLocation = FMath::VInterpTo(GetRelativeLocation(), BasePose.GetLocation(), DeltaTime, RaiseInterpSpeed);
	const float RotationAlpha = FMath::Clamp(DeltaTime * RaiseInterpSpeed, 0.f, 1.f);
	const FQuat NewRotation = FQuat::Slerp(GetRelativeRotation().Quaternion(), BasePose.GetRotation(), RotationAlpha);
	SetRelativeLocationAndRotation(NewLocation, NewRotation);

	if (!bFocusModifierHeld)
	{
		UpdateAutoFocus();
	}

	UpdateAutoExposure();

	if (UCameraComponent* PlayerCamera = Character->GetFirstPersonCameraComponent())
	{
		const float TargetFOV = bIsAiming ? GetFOVForFocalLengthMM(GetFocalLengthMM()) : DefaultFOV;
		PlayerCamera->FieldOfView = FMath::FInterpTo(PlayerCamera->FieldOfView, TargetFOV, DeltaTime, RaiseInterpSpeed);

		if (bIsAiming)
		{
			PlayerCamera->PostProcessBlendWeight = 1.f;
			ApplyExposureSettings(PlayerCamera->PostProcessSettings);

			if (GFrameCounter % 90 == 0)
			{
				UE_LOG(LogTemp, Warning, TEXT("[ExposureDiag] Aperture=%.2f ShutterSpeed=%.2f ISO=%.2f ExposureCompensationEV=%.2f Medium=%s AutoExposureBias=%.2f PhysicalExposureApplied=%d"),
					Aperture, ShutterSpeed, ISO, ExposureCompensationEV,
					CurrentBodyDefinition.MediumType == ECameraMediumType::Film ? TEXT("Film") : TEXT("Digital"),
					PlayerCamera->PostProcessSettings.AutoExposureBias,
					PlayerCamera->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure);
			}
		}
		else
		{
			PlayerCamera->PostProcessBlendWeight = 0.f;
		}
	}

	if (LensCapture != nullptr)
	{
		LensCapture->FOVAngle = GetFOVForFocalLengthMM(GetFocalLengthMM());
		ApplyExposureSettings(LensCapture->PostProcessSettings,  true);
	}

	if (PhotoCapture != nullptr)
	{
		if (UCameraComponent* PlayerCamera = Character->GetFirstPersonCameraComponent())
		{
			PhotoCapture->FOVAngle = PlayerCamera->FieldOfView;
		}
		PhotoCapture->SetRelativeRotation(FRotator(0.f, 0.f, GetRollDegrees()));
		ApplyExposureSettings(PhotoCapture->PostProcessSettings,  true);
	}
}

void UTP_CameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ViewfinderWidgetInstance != nullptr)
	{
		ViewfinderWidgetInstance->RemoveFromParent();
		ViewfinderWidgetInstance = nullptr;
	}

	if (ShutterWidgetInstance != nullptr)
	{
		ShutterWidgetInstance->RemoveFromParent();
		ShutterWidgetInstance = nullptr;
	}

	if (LensInventoryWidgetInstance != nullptr)
	{
		LensInventoryWidgetInstance->RemoveFromParent();
		LensInventoryWidgetInstance = nullptr;
	}

	if (ExposureModeToastWidgetInstance != nullptr)
	{
		ExposureModeToastWidgetInstance->RemoveFromParent();
		ExposureModeToastWidgetInstance = nullptr;
	}

	if (Character != nullptr)
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(Character->GetController()))
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
			{
				Subsystem->RemoveMappingContext(CameraMappingContext);
			}
		}
	}

	if (PhotoCapture != nullptr)
	{
		PhotoCapture->DestroyComponent();
		PhotoCapture = nullptr;
	}

	if (LensCapture != nullptr)
	{
		LensCapture->DestroyComponent();
		LensCapture = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void UTP_CameraComponent::Input_ToggleAim(const FInputActionValue& Value)
{
	ToggleViewfinder();
}

void UTP_CameraComponent::Input_Zoom(const FInputActionValue& Value)
{
	const float Delta = Value.Get<float>();

	if (bRollModifierHeld)
	{
		CurrentRollDegrees = NormalizeRollDegrees(CurrentRollDegrees + (Delta > 0.f ? RollStepDegrees : -RollStepDegrees));
		return;
	}

	if (!bIsAiming)
	{
		return;
	}

	const bool bApertureIsSolved = (ExposureMode == ECameraExposureMode::ShutterPriority || ExposureMode == ECameraExposureMode::Auto);
	const bool bShutterIsSolved = (ExposureMode == ECameraExposureMode::AperturePriority || ExposureMode == ECameraExposureMode::ISOPriority || ExposureMode == ECameraExposureMode::Auto);
	const bool bISOIsSolved = (ExposureMode == ECameraExposureMode::Auto);

	if (bApertureModifierHeld)
	{
		if (!bApertureIsSolved)
		{
			Aperture = FMath::Clamp(Aperture + Delta * ApertureStep, MinAperture, MaxAperture);
		}
	}
	else if (bShutterSpeedModifierHeld)
	{
		if (!bShutterIsSolved)
		{
			ShutterSpeed = FMath::Clamp(ShutterSpeed + Delta * ShutterSpeedStep, MinShutterSpeed, MaxShutterSpeed);
		}
	}
	else if (bISOModifierHeld)
	{
		if (!bISOIsSolved)
		{
			ISO = FMath::Clamp(ISO + Delta * ISOStep, MinISO, MaxISO);
		}
	}
	else if (bFocusModifierHeld)
	{
		FocalDistance = FMath::Clamp(FocalDistance + Delta * FocusStep, MinFocusDistance, MaxFocusDistance);
	}
	else if (bExposureModeModifierHeld)
	{
		CycleExposureMode(Delta > 0.f ? 1 : -1);
	}
	else
	{

		const float FocalRange = MaxFocalLengthMM - MinFocalLengthMM;
		if (FocalRange > KINDA_SMALL_NUMBER)
		{
			const float CurrentFocalLength = GetFocalLengthMM();
			const float NewFocalLength = FMath::Clamp(CurrentFocalLength + Delta * ZoomStepMM, MinFocalLengthMM, MaxFocalLengthMM);
			ZoomAlpha = (NewFocalLength - MinFocalLengthMM) / FocalRange;
		}
	}
}

void UTP_CameraComponent::Input_TakePhoto(const FInputActionValue& Value)
{
	TakePhoto();
}

void UTP_CameraComponent::Input_ApertureModifierStarted(const FInputActionValue& Value)
{
	bApertureModifierHeld = true;
}

void UTP_CameraComponent::Input_ApertureModifierCompleted(const FInputActionValue& Value)
{
	bApertureModifierHeld = false;
}

void UTP_CameraComponent::Input_ShutterModifierStarted(const FInputActionValue& Value)
{
	bShutterSpeedModifierHeld = true;
}

void UTP_CameraComponent::Input_ShutterModifierCompleted(const FInputActionValue& Value)
{
	bShutterSpeedModifierHeld = false;
}

void UTP_CameraComponent::Input_ISOModifierStarted(const FInputActionValue& Value)
{
	bISOModifierHeld = true;
}

void UTP_CameraComponent::Input_ISOModifierCompleted(const FInputActionValue& Value)
{
	bISOModifierHeld = false;
}

void UTP_CameraComponent::Input_FocusModifierStarted(const FInputActionValue& Value)
{
	bFocusModifierHeld = true;
	UE_LOG(LogTemp, Log, TEXT("[Camera] Focus modifier held (manual focus)"));
}

void UTP_CameraComponent::Input_FocusModifierCompleted(const FInputActionValue& Value)
{
	bFocusModifierHeld = false;
	UE_LOG(LogTemp, Log, TEXT("[Camera] Focus modifier released (autofocus resumed)"));
}

void UTP_CameraComponent::Input_OpenLensInventory(const FInputActionValue& Value)
{
	ToggleLensInventory();
}

void UTP_CameraComponent::Input_RollModifierStarted(const FInputActionValue& Value)
{
	bRollModifierHeld = true;
}

void UTP_CameraComponent::Input_RollModifierCompleted(const FInputActionValue& Value)
{
	bRollModifierHeld = false;
}

void UTP_CameraComponent::Input_ExposureModeModifierStarted(const FInputActionValue& Value)
{
	bExposureModeModifierHeld = true;
}

void UTP_CameraComponent::Input_ExposureModeModifierCompleted(const FInputActionValue& Value)
{
	bExposureModeModifierHeld = false;
}

void UTP_CameraComponent::ApplyExposureSettings(FPostProcessSettings& PPS, bool bIsSceneCapture) const
{

	PPS.bOverride_AutoExposureMethod = true;
	PPS.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;

	PPS.bOverride_CameraISO = true;
	PPS.CameraISO = ISO;

	PPS.bOverride_CameraShutterSpeed = true;
	PPS.CameraShutterSpeed = ShutterSpeed;

	PPS.bOverride_DepthOfFieldFstop = true;
	PPS.DepthOfFieldFstop = Aperture;

	PPS.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PPS.AutoExposureApplyPhysicalCameraExposure = false;

	PPS.bOverride_AutoExposureBias = true;
	PPS.AutoExposureBias = ExposureCompensationEV;

	if (bIsSceneCapture)
	{
		PPS.AutoExposureBias += CaptureExposureCompensationEV;
	}

	PPS.bOverride_DepthOfFieldFocalDistance = true;
	PPS.DepthOfFieldFocalDistance = FocalDistance;

	const float MotionBlurAmount = FMath::GetMappedRangeValueClamped(
		FVector2D(MinShutterSpeed, MaxShutterSpeed), FVector2D(MaxMotionBlurAmount, 0.f), ShutterSpeed);
	PPS.bOverride_MotionBlurAmount = true;
	PPS.MotionBlurAmount = MotionBlurAmount;

	const float FilmGrain = FMath::GetMappedRangeValueClamped(
		FVector2D(MinISO, MaxISO), FVector2D(0.f, MaxFilmGrainIntensity), ISO);
	PPS.bOverride_FilmGrainIntensity = true;
	PPS.FilmGrainIntensity = FilmGrain;
}

void UTP_CameraComponent::ApplyCaptureLumenOverride(FPostProcessSettings& PPS, float SurfaceCacheResolution)
{
	PPS.bOverride_DynamicGlobalIlluminationMethod = true;
	PPS.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;

	PPS.bOverride_ReflectionMethod = true;
	PPS.ReflectionMethod = EReflectionMethod::Lumen;

	// Secondary views each keep their own full Lumen surface cache at scale 1; forcing that
	// for the live-view capture (which runs every frame at just 256x144) was blowing the VRAM
	// budget on 8GB cards. Keep the photo snapshot capture at full res, drop the live view.
	PPS.bOverride_LumenSurfaceCacheResolution = true;
	PPS.LumenSurfaceCacheResolution = SurfaceCacheResolution;
}

void UTP_CameraComponent::UpdateAutoFocus()
{
	if (Character == nullptr)
	{
		return;
	}

	UCameraComponent* PlayerCamera = Character->GetFirstPersonCameraComponent();
	if (PlayerCamera == nullptr)
	{
		return;
	}

	const FVector Start = PlayerCamera->GetComponentLocation();
	const FVector End = Start + PlayerCamera->GetForwardVector() * MaxFocusDistance;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Character);

	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams))
	{
		FocalDistance = FMath::Clamp(FVector::Dist(Start, Hit.ImpactPoint), MinFocusDistance, MaxFocusDistance);
		FocusedActor = Hit.GetActor();
	}
	else
	{
		FocalDistance = MaxFocusDistance;
		FocusedActor = nullptr;
	}
}

void UTP_CameraComponent::UpdateAutoExposure()
{
	switch (ExposureMode)
	{
	case ECameraExposureMode::Manual:
		break;

	case ECameraExposureMode::AperturePriority:
	case ECameraExposureMode::ISOPriority:

		ShutterSpeed = FMath::Clamp(SolveShutterSpeedForEV(Aperture, ISO, TargetEV), MinShutterSpeed, MaxShutterSpeed);
		break;

	case ECameraExposureMode::ShutterPriority:
		Aperture = FMath::Clamp(SolveApertureForEV(ShutterSpeed, ISO, TargetEV), MinAperture, MaxAperture);
		break;

	case ECameraExposureMode::Auto:
		{

			ISO = MinISO;
			const float CandidateShutterSpeed = SolveShutterSpeedForEV(Aperture, ISO, TargetEV);
			if (CandidateShutterSpeed < MinShutterSpeed || CandidateShutterSpeed > MaxShutterSpeed)
			{
				ShutterSpeed = FMath::Clamp(CandidateShutterSpeed, MinShutterSpeed, MaxShutterSpeed);
				ISO = FMath::Clamp(SolveISOForEV(Aperture, ShutterSpeed, TargetEV), MinISO, MaxISO);
			}
			else
			{
				ShutterSpeed = CandidateShutterSpeed;
			}
		}
		break;
	}

	ExposureCompensationEV = TargetEV - ComputeExposureEV(Aperture, ShutterSpeed, ISO);
}
