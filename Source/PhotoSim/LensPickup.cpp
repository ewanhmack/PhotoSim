#include "LensPickup.h"
#include "LensGridInventoryComponent.h"
#include "TP_PickUpComponent.h"
#include "PhotoSimCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ALensPickup::ALensPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> LensMeshAsset(TEXT("/Game/PhotoSim/Meshes/Lens.Lens"));

	LensMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LensMesh"));
	LensMesh->SetupAttachment(RootComponent);
	LensMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LensMesh->SetCastShadow(true);
	LensMesh->SetMobility(EComponentMobility::Movable);
	if (LensMeshAsset.Object != nullptr)
	{
		LensMesh->SetStaticMesh(LensMeshAsset.Object);
	}

	PickupTrigger = CreateDefaultSubobject<UTP_PickUpComponent>(TEXT("PickupTrigger"));
	PickupTrigger->SetupAttachment(RootComponent);
	PickupTrigger->SetRelativeLocation(FVector(0.f, 0.f, 5.f));

	PickupTrigger->OnPickUp.AddDynamic(this, &ALensPickup::HandlePickUp);
}

float ALensPickup::ComputeLengthScaleForFocalLength(float FocalLengthMM)
{
	return FMath::GetMappedRangeValueClamped(
		FVector2D(MinCatalogFocalLengthMM, MaxCatalogFocalLengthMM),
		FVector2D(MinLengthScale, MaxLengthScale),
		FocalLengthMM);
}

void ALensPickup::BeginPlay()
{
	Super::BeginPlay();
	ApplyVisuals();
}

void ALensPickup::ApplyVisuals()
{
	if (LensMesh == nullptr)
	{
		return;
	}

	if (!LensDefinition.OverrideMesh.IsNull())
	{
		if (UStaticMesh* const OverrideMesh = LensDefinition.OverrideMesh.LoadSynchronous())
		{
			LensMesh->SetStaticMesh(OverrideMesh);
		}
	}

	const float LengthScale = ComputeLengthScaleForFocalLength(LensDefinition.MaxFocalLengthMM) * NativeMeshScaleCorrection;
	LensMesh->SetRelativeScale3D(FVector(LengthScale));
}

void ALensPickup::HandlePickUp(APhotoSimCharacter* PickUpCharacter)
{
	if (PickUpCharacter == nullptr)
	{
		return;
	}

	// Some Blueprint pickup subclasses lose their serialized PickupTrigger reference at the
	// Blueprint-asset level even though the native subobject genuinely exists - recover it by
	// class instead of by the broken reference. Same defect as ACameraPickup's PickupTrigger.
	if (PickupTrigger == nullptr)
	{
		PickupTrigger = FindComponentByClass<UTP_PickUpComponent>();
	}

	ULensGridInventoryComponent* LensInventory = PickUpCharacter->GetLensInventoryComponent();
	if (LensInventory == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Lens] %s picked up but the character has no lens inventory component - leaving it in the world."), *GetName());
		return;
	}

	if (LensInventory->AddLens(LensDefinition).IsValid())
	{
		if (PickupTrigger != nullptr)
		{
			PickupTrigger->ConsumePickup();
		}
		Destroy();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[Lens] %s picked up but the lens inventory is full - leaving it in the world."), *GetName());
	}
}
