#include "CameraPickup.h"
#include "TP_CameraComponent.h"
#include "TP_PickUpComponent.h"
#include "PhotoSimCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ACameraPickup::ACameraPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;

	CameraComponent = CreateDefaultSubobject<UTP_CameraComponent>(TEXT("CameraModel"));
	CameraComponent->SetupAttachment(RootComponent);

	// Temporary diagnostic: confirm CreateDefaultSubobject actually returned something, and on
	// which class - CameraComponent has been observed null later on a runtime-spawned instance.
	// Remove with the rest of the [CameraDrop] diagnostics once the pickup bug is found.
	UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s constructor assigned CameraComponent = %s"),
		*GetClass()->GetName(), CameraComponent != nullptr ? TEXT("valid") : TEXT("NULL"));

	PickupTrigger = CreateDefaultSubobject<UTP_PickUpComponent>(TEXT("PickupTrigger"));
	PickupTrigger->SetupAttachment(RootComponent);
	PickupTrigger->SetRelativeLocation(FVector(0.f, 0.f, 5.f));

	PickupTrigger->OnPickUp.AddDynamic(this, &ACameraPickup::HandlePickUp);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CameraMeshAsset(TEXT("/Game/PhotoSim/Meshes/SM_Camera.SM_Camera"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ScreenMaterialAsset(TEXT("/Game/PhotoSim/Materials/M_CameraScreen.M_CameraScreen"));
	ScreenMaterialBase = ScreenMaterialAsset.Object;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(CameraComponent);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCastShadow(true);
	Body->SetMobility(EComponentMobility::Movable);
	if (CameraMeshAsset.Object != nullptr)
	{
		Body->SetStaticMesh(CameraMeshAsset.Object);
	}

	Screen = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Screen"));
	Screen->SetupAttachment(CameraComponent);
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Screen->SetCastShadow(false);
	Screen->SetMobility(EComponentMobility::Movable);
	if (CubeMeshAsset.Object != nullptr)
	{
		Screen->SetStaticMesh(CubeMeshAsset.Object);
	}
	if (ScreenMaterialBase != nullptr)
	{
		Screen->SetMaterial(0, ScreenMaterialBase);
	}

	Screen->SetRelativeLocation(FVector(-3.5f, 0.f, 0.f));
	Screen->SetRelativeScale3D(FVector(0.02f, 0.05f, 0.04f));
}

void ACameraPickup::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s BeginPlay - CameraComponent %s"),
		*GetName(), CameraComponent != nullptr ? TEXT("valid") : TEXT("NULL"));

	// Temporary diagnostic: CameraComponent has been observed null here on every runtime-spawned
	// instance of this Blueprint, placed-in-level instances excepted. Check whether the actual
	// subobject still exists on the actor (pointer gone stale) or genuinely never got created.
	// Remove with the rest of the [CameraDrop] diagnostics once the pickup bug is found.
	if (CameraComponent == nullptr)
	{
		UTP_CameraComponent* const FoundCamera = FindComponentByClass<UTP_CameraComponent>();
		UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s CameraComponent was null - FindComponentByClass found %s"),
			*GetName(), FoundCamera != nullptr ? TEXT("a live UTP_CameraComponent") : TEXT("NOTHING"));
		CameraComponent = FoundCamera;
	}

	// Temporary diagnostic: checking whether a Blueprint-level scale override on CameraModel
	// (the compensating scale AttachCamera's KeepRelative rule is supposed to preserve) actually
	// survives on a runtime-spawned instance, same as the CameraComponent pointer did not. Remove
	// with the rest of the [HipPose] diagnostics once the re-equip scale bug is found.
	UE_LOG(LogTemp, Warning, TEXT("[HipPose] %s BeginPlay - CameraComponent scale %s, Body %s (scale %s), Screen %s (scale %s)"),
		*GetName(),
		CameraComponent != nullptr ? *CameraComponent->GetRelativeScale3D().ToString() : TEXT("N/A - NULL"),
		Body != nullptr ? TEXT("valid") : TEXT("NULL"),
		Body != nullptr ? *Body->GetRelativeScale3D().ToString() : TEXT("N/A"),
		Screen != nullptr ? TEXT("valid") : TEXT("NULL"),
		Screen != nullptr ? *Screen->GetRelativeScale3D().ToString() : TEXT("N/A"));

	if (!BodyDefinition.OverrideMesh.IsNull() && Body != nullptr)
	{
		if (UStaticMesh* const OverrideMesh = BodyDefinition.OverrideMesh.LoadSynchronous())
		{

			Body->SetStaticMesh(OverrideMesh);
		}
	}
}

void ACameraPickup::DropEquippedCamera(APhotoSimCharacter* Character)
{
	UTP_CameraComponent* ExistingCamera = nullptr;
	Character->GetInstanceComponents().FindItemByClass<UTP_CameraComponent>(&ExistingCamera);
	if (ExistingCamera == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] No camera currently equipped on %s - nothing to drop."), *Character->GetName());
		return;
	}

	// Capture what's needed to respawn the dropped pickup, and the spawn transform, before
	// touching any state - but don't actually spawn yet. SpawnActor runs the new pickup's
	// BeginPlay synchronously, and its PickupTrigger sphere can immediately overlap the
	// character at this 100-unit offset, re-entering HandlePickUp/DropEquippedCamera while
	// the old camera is still fully attached. That recursive call used to see the same
	// "existing" camera again and spawn a second duplicate pickup, leaving a stale
	// UTP_CameraComponent behind that failed AttachCamera's single-slot guard on every
	// pickup attempt afterward. Destroying the old camera first closes that window.
	UWorld* World = Character->GetWorld();
	const FVector SpawnLocation = Character->GetActorLocation() + Character->GetActorForwardVector() * 100.f;
	TSubclassOf<AActor> PickupClass = ExistingCamera->GetEquippedPickupClass();
	if (PickupClass == nullptr)
	{
		PickupClass = ACameraPickup::StaticClass();
	}

	TArray<USceneComponent*> AttachedParts = ExistingCamera->GetAttachChildren();
	for (USceneComponent* Part : AttachedParts)
	{
		Character->RemoveInstanceComponent(Part);
		Part->Rename(nullptr, GetTransientPackage());
		Part->DestroyComponent();
	}

	Character->RemoveInstanceComponent(ExistingCamera);
	ExistingCamera->Rename(nullptr, GetTransientPackage());
	ExistingCamera->DestroyComponent();

	if (World != nullptr)
	{
		ACameraPickup* DroppedPickup = World->SpawnActor<ACameraPickup>(PickupClass, SpawnLocation, FRotator::ZeroRotator);
		UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] Dropped %s at %s -> spawned %s"),
			*PickupClass->GetName(), *SpawnLocation.ToString(), DroppedPickup != nullptr ? *DroppedPickup->GetName() : TEXT("NULL (SpawnActor failed)"));
	}
}

void ACameraPickup::HandlePickUp(APhotoSimCharacter* PickUpCharacter)
{
	// Temporary diagnostic: log before the early-out, not after - a null CameraComponent
	// hits "return" before the log line below ever runs, which looks identical to this
	// function never being called at all. Remove with the rest of the [CameraDrop] diagnostics.
	UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] HandlePickUp called on %s - CameraComponent %s, PickUpCharacter %s"),
		*GetName(), CameraComponent != nullptr ? TEXT("valid") : TEXT("NULL"),
		PickUpCharacter != nullptr ? TEXT("valid") : TEXT("NULL"));

	if (CameraComponent == nullptr || PickUpCharacter == nullptr)
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] HandlePickUp entered on %s at %s, character at %s"),
		*GetName(), *GetActorLocation().ToString(), *PickUpCharacter->GetActorLocation().ToString());

	// DropEquippedCamera below can spawn the replacement pickup close enough to immediately
	// overlap PickUpCharacter, re-entering this function before this pickup has attached its own
	// camera. That reentrant call would see no camera equipped yet, attach the replacement, and
	// leave this pickup's own AttachCamera call below to fail the single-slot guard - so the
	// camera you actually walked up to silently never equips. Ignore the reentrant call instead;
	// its pickup is left alone and can still be picked up normally once the player is no longer
	// overlapping it.
	static bool bIsProcessingPickup = false;
	if (bIsProcessingPickup)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] Reentrant HandlePickUp on %s ignored - a swap is already in progress."), *GetName());
		return;
	}
	TGuardValue<bool> ReentrancyGuard(bIsProcessingPickup, true);

	DropEquippedCamera(PickUpCharacter);

	// Temporary diagnostic: scale right before AttachCamera runs, so a wrong scale already on
	// CameraComponent before attach (Blueprint override never applied) and one AttachCamera itself
	// introduces are distinguishable. Remove with the rest of the [HipPose] diagnostics.
	UE_LOG(LogTemp, Warning, TEXT("[HipPose] %s pre-attach - CameraComponent relative scale %s"),
		*GetName(), *CameraComponent->GetRelativeScale3D().ToString());

	if (!CameraComponent->AttachCamera(PickUpCharacter))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s failed to attach - single-slot guard rejected it."), *GetName());
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s attached successfully."), *GetName());

	UE_LOG(LogTemp, Warning, TEXT("[HipPose] %s post-attach - CameraComponent relative scale %s, world scale %s, relative location %s (HipPose location %s)"),
		*GetName(), *CameraComponent->GetRelativeScale3D().ToString(), *CameraComponent->GetComponentScale().ToString(),
		*CameraComponent->GetRelativeLocation().ToString(), *CameraComponent->HipPose.GetLocation().ToString());

	for (UStaticMeshComponent* const Part : { Body, Screen })
	{
		if (Part != nullptr)
		{
			Part->Rename(nullptr, PickUpCharacter);
			PickUpCharacter->AddInstanceComponent(Part);
		}
	}

	CameraComponent->SetEquippedPickupClass(GetClass());
	CameraComponent->SetupLiveViewScreen(Screen, ScreenMaterialBase);

	CameraComponent->ConfigureFromBodyDefinition(BodyDefinition);

	PickupTrigger->ConsumePickup();
	Destroy();
}
