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

	if (UWorld* World = Character->GetWorld())
	{
		const FVector SpawnLocation = Character->GetActorLocation() + Character->GetActorForwardVector() * 100.f;

		TSubclassOf<AActor> PickupClass = ExistingCamera->GetEquippedPickupClass();
		if (PickupClass == nullptr)
		{
			PickupClass = ACameraPickup::StaticClass();
		}
		World->SpawnActor<ACameraPickup>(PickupClass, SpawnLocation, FRotator::ZeroRotator);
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
}

void ACameraPickup::HandlePickUp(APhotoSimCharacter* PickUpCharacter)
{

	UE_LOG(LogTemp, Warning, TEXT("[PickupDiag] HandlePickUp: this=%s CameraComponent=%s PickUpCharacter=%s"),
		*GetName(), *GetNameSafe(CameraComponent), *GetNameSafe(PickUpCharacter));

	if (CameraComponent == nullptr || PickUpCharacter == nullptr)
	{
		return;
	}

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

	PickupTrigger->ConsumePickup();
	Destroy();
}
