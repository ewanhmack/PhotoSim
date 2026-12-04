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

	// BP_CameraPickup's CameraComponent and PickupTrigger references aren't linked to their
	// subobjects at the Blueprint-asset level, so freshly spawned instances see them null here
	// even though the components genuinely exist - this recovers them by class instead of by the
	// broken reference. The real fix is a one-time relink in the Blueprint editor's Components panel.
	if (CameraComponent == nullptr)
	{
		CameraComponent = FindComponentByClass<UTP_CameraComponent>();
	}

	if (PickupTrigger == nullptr)
	{
		PickupTrigger = FindComponentByClass<UTP_PickUpComponent>();
	}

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
		World->SpawnActor<ACameraPickup>(PickupClass, SpawnLocation, FRotator::ZeroRotator);
	}
}

void ACameraPickup::HandlePickUp(APhotoSimCharacter* PickUpCharacter)
{
	// BeginPlay's recovery of these two (see above) only runs once the owning World has begun
	// play, which SpawnActor does not guarantee - an actor picked up immediately after spawning,
	// before BeginPlay fires, would otherwise hit the same broken Blueprint-asset reference here.
	if (CameraComponent == nullptr)
	{
		CameraComponent = FindComponentByClass<UTP_CameraComponent>();
	}

	if (PickupTrigger == nullptr)
	{
		PickupTrigger = FindComponentByClass<UTP_PickUpComponent>();
	}

	if (CameraComponent == nullptr || PickUpCharacter == nullptr)
	{
		return;
	}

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
		return;
	}
	TGuardValue<bool> ReentrancyGuard(bIsProcessingPickup, true);

	DropEquippedCamera(PickUpCharacter);

	if (!CameraComponent->AttachCamera(PickUpCharacter))
	{
		return;
	}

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

	if (PickupTrigger != nullptr)
	{
		PickupTrigger->ConsumePickup();
	}
	Destroy();
}
