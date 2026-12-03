#include "PhotoSimCharacter.h"
#include "InventoryComponent.h"
#include "StaminaComponent.h"
#include "LensGridInventoryComponent.h"
#include "LensJSONImporter.h"
#include "Misc/Paths.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

APhotoSimCharacter::APhotoSimCharacter()
{

	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(-10.f, 0.f, 60.f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;

	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh1P"));
	Mesh1P->SetOnlyOwnerSee(true);
	Mesh1P->SetupAttachment(FirstPersonCameraComponent);
	Mesh1P->bCastDynamicShadow = false;
	Mesh1P->CastShadow = false;

	Mesh1P->SetRelativeLocation(FVector(-30.f, 0.f, -150.f));

	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;

	WeightToSpeedMultiplierCurve.EditorCurveData.AddKey(0.f, 1.f);
	WeightToSpeedMultiplierCurve.EditorCurveData.AddKey(10.f, 1.f);

	InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
	StaminaComponent = CreateDefaultSubobject<UStaminaComponent>(TEXT("StaminaComponent"));
	LensInventoryComponent = CreateDefaultSubobject<ULensGridInventoryComponent>(TEXT("LensInventoryComponent"));
}

void APhotoSimCharacter::BeginPlay()
{

	Super::BeginPlay();

	InventoryComponent->OnWeightChanged.AddUObject(this, &APhotoSimCharacter::OnWeightChangedHandler);
	StaminaComponent->OnExhausted.AddUObject(this, &APhotoSimCharacter::ForceStopSprint);

	RecomputeMovementSpeed();
	SeedStarterLens();
}

void APhotoSimCharacter::SeedStarterLens()
{

	const FString CatalogPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("PhotoSim/Data/LensCatalog.json"));

	TArray<FLensDefinition> Catalog;
	TArray<FString> Warnings;
	ULensJSONImporter::ImportLensesFromFile(CatalogPath, Catalog, Warnings);

	for (const FString& Warning : Warnings)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Character] Lens catalog import: %s"), *Warning);
	}

	const FLensDefinition* StandardPrime = Catalog.FindByPredicate([](const FLensDefinition& Lens)
	{
		return Lens.IsPrime() && FMath::IsNearlyEqual(Lens.MinFocalLengthMM, 50.f);
	});

	FLensDefinition StarterLens;
	if (StandardPrime != nullptr)
	{
		StarterLens = *StandardPrime;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[Character] Lens catalog failed to load or had no 50mm prime (%s) - falling back to a hardcoded default lens."), *CatalogPath);
		StarterLens = { FText::FromString(TEXT("24-70mm Standard Zoom")), 2.8f, 16.f, 24.f, 70.f, 4.f, 38.f };
	}

	const FGuid StarterLensId = LensInventoryComponent->AddLens(StarterLens);
	if (StarterLensId.IsValid())
	{
		LensInventoryComponent->MoveLensToHotbar(StarterLensId, 0);
	}
}

void APhotoSimCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{

		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APhotoSimCharacter::Move);

		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APhotoSimCharacter::Look);

		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &APhotoSimCharacter::ToggleCrouch);

		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &APhotoSimCharacter::StartSprint);
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &APhotoSimCharacter::StopSprint);
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void APhotoSimCharacter::Move(const FInputActionValue& Value)
{

	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{

		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
		AddMovementInput(GetActorRightVector(), MovementVector.X);
	}
}

void APhotoSimCharacter::Look(const FInputActionValue& Value)
{

	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{

		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void APhotoSimCharacter::ToggleCrouch(const FInputActionValue& Value)
{
	UE_LOG(LogTemplateCharacter, Log, TEXT("ToggleCrouch fired. bIsCrouched=%d CanCrouch=%d NavAgentProps.bCanCrouch=%d"),
		bIsCrouched, CanCrouch(), GetCharacterMovement()->NavAgentProps.bCanCrouch);

	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void APhotoSimCharacter::StartSprint(const FInputActionValue& Value)
{

	if (!StaminaComponent->CanStartSprinting())
	{
		return;
	}

	bWantsToSprint = true;
	StaminaComponent->NotifySprintStarted();
	RecomputeMovementSpeed();
}

void APhotoSimCharacter::StopSprint(const FInputActionValue& Value)
{
	bWantsToSprint = false;
	StaminaComponent->NotifySprintStopped();
	RecomputeMovementSpeed();
}

void APhotoSimCharacter::ForceStopSprint()
{
	bWantsToSprint = false;
	StaminaComponent->NotifySprintStopped();
	RecomputeMovementSpeed();
}

void APhotoSimCharacter::RecomputeMovementSpeed()
{
	const float Mult = WeightToSpeedMultiplierCurve.GetRichCurveConst()->Eval(InventoryComponent->GetTotalWeightKG());
	GetCharacterMovement()->MaxWalkSpeed = (bWantsToSprint ? SprintSpeed : WalkSpeed) * Mult;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed * Mult;
}

void APhotoSimCharacter::OnWeightChangedHandler(float NewTotalWeightKG)
{
	RecomputeMovementSpeed();
}

void APhotoSimCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	if (FirstPersonCameraComponent != nullptr)
	{
		FirstPersonCameraComponent->AddLocalOffset(FVector(0.f, 0.f, -ScaledHalfHeightAdjust));
	}
}

void APhotoSimCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	if (FirstPersonCameraComponent != nullptr)
	{
		FirstPersonCameraComponent->AddLocalOffset(FVector(0.f, 0.f, ScaledHalfHeightAdjust));
	}
}
