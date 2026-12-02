// Copyright Epic Games, Inc. All Rights Reserved.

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

	PickupTrigger = CreateDefaultSubobject<UTP_PickUpComponent>(TEXT("PickupTrigger"));
	PickupTrigger->SetupAttachment(RootComponent);
	PickupTrigger->SetRelativeLocation(FVector(0.f, 0.f, 5.f));

	PickupTrigger->OnPickUp.AddDynamic(this, &ACameraPickup::HandlePickUp);

	// The visual model: an imported mesh (its own material/texture come along with it) plus a
	// small overlay quad for the live-view screen. Both are direct components of this actor
	// (attached to CameraComponent so they move together with it) rather than nested inside
	// CameraComponent, so a Blueprint made from this class inherits them reliably.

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

	// Starting guesses only - the imported mesh's real dimensions/pivot aren't known here, so
	// both of these will need a visual nudge in the editor once you can see the actual model.
	// Body is left at identity (adjust its relative Location/Rotation/Scale in the Details panel
	// to fit HipPose/ViewfinderPose properly). Screen is a small quad placeholder positioned
	// roughly where a rear LCD would sit - drag it to match the real model's screen by eye.
	Screen->SetRelativeLocation(FVector(-3.5f, 0.f, 0.f));
	Screen->SetRelativeScale3D(FVector(0.02f, 0.05f, 0.04f));
}

void ACameraPickup::BeginPlay()
{
	Super::BeginPlay();

	if (!BodyDefinition.OverrideMesh.IsNull() && Body != nullptr)
	{
		if (UStaticMesh* const OverrideMesh = BodyDefinition.OverrideMesh.LoadSynchronous())
		{
			// Mesh only - never touches Body's Transform, so whatever Scale/Location/Rotation is
			// hand-tuned on Body in the Blueprint editor is what actually shows up in-game.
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
		return;
	}

	if (UWorld* World = Character->GetWorld())
	{
		const FVector SpawnLocation = Character->GetActorLocation() + Character->GetActorForwardVector() * 100.f;

		// Spawn the exact subclass the camera was picked up from (see SetEquippedPickupClass's
		// own comment) rather than the generic base ACameraPickup - that carries over every
		// per-body tuning (Body's mesh, HipPose/ViewfinderPose, RaiseInterpSpeed, BodyDefinition,
		// the rig's own scale correction for an oversized mesh import, all of it) in one step.
		// Copying each of those by hand here, one property at a time, is exactly how this kept
		// resurfacing as a new symptom each time one more turned out to be body-specific too.
		TSubclassOf<AActor> PickupClass = ExistingCamera->GetEquippedPickupClass();
		if (PickupClass == nullptr)
		{
			PickupClass = ACameraPickup::StaticClass();
		}
		World->SpawnActor<ACameraPickup>(PickupClass, SpawnLocation, FRotator::ZeroRotator);
	}

	// The Body/Screen mesh parts were handed off to the character alongside the camera component
	// itself (see the Rename/AddInstanceComponent loop below) - they're scene-attached children of
	// ExistingCamera, not owned by it, so they need clearing out here too or they're left behind
	// as orphaned floating meshes. Copy the attach-children list first: destroying a component
	// detaches it, which would otherwise mutate the array this loop is walking.
	//
	// Renamed into the transient package before destroying: DestroyComponent() alone doesn't free
	// up "Body"/"Screen" in the character's own namespace until this object is actually garbage
	// collected, which isn't immediate - the next camera's own same-named parts would otherwise
	// silently rename to "StaticMeshComponent_N" instead when picked up moments later.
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
}

void ACameraPickup::HandlePickUp(APhotoSimCharacter* PickUpCharacter)
{
	// Temporary diagnostic for the camera-swap pickup-not-retriggering bug - remove once closed.
	UE_LOG(LogTemp, Warning, TEXT("[PickupDiag] HandlePickUp: this=%s CameraComponent=%s PickUpCharacter=%s"),
		*GetName(), *GetNameSafe(CameraComponent), *GetNameSafe(PickUpCharacter));

	if (CameraComponent == nullptr || PickUpCharacter == nullptr)
	{
		return;
	}

	// Swap rather than refuse: without this, AttachCamera below silently fails whenever a camera
	// is already equipped, which is exactly what made Current Camera pointless to look at - there
	// was never a way to change it mid-game.
	DropEquippedCamera(PickUpCharacter);

	if (!CameraComponent->AttachCamera(PickUpCharacter))
	{
		return;
	}

	// The visual mesh parts are only scene-attached to CameraComponent, not owned by it - they
	// still belong to this actor. Rename() moves actual ownership (Outer) to the character, the
	// same way AttachCamera just did for CameraComponent itself; without it, Destroy() below
	// would garbage-collect these meshes along with this actor.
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
