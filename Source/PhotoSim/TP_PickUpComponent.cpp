#include "TP_PickUpComponent.h"

UTP_PickUpComponent::UTP_PickUpComponent()
{

	SphereRadius = 32.f;
}

void UTP_PickUpComponent::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Warning, TEXT("[PickupDiag] BeginPlay: this=%s (owner=%s) CollisionEnabled=%d CollisionProfile=%s SphereRadius=%.1f"),
		*GetName(), *GetNameSafe(GetOwner()), (int32)GetCollisionEnabled(), *GetCollisionProfileName().ToString(), GetUnscaledSphereRadius());

	OnComponentBeginOverlap.AddDynamic(this, &UTP_PickUpComponent::OnSphereBeginOverlap);
}

void UTP_PickUpComponent::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{

	UE_LOG(LogTemp, Warning, TEXT("[PickupDiag] OnSphereBeginOverlap: this=%s (owner=%s) OtherActor=%s IsCharacter=%d"),
		*GetName(), *GetNameSafe(GetOwner()), *GetNameSafe(OtherActor), Cast<APhotoSimCharacter>(OtherActor) != nullptr);

	APhotoSimCharacter* Character = Cast<APhotoSimCharacter>(OtherActor);
	if(Character != nullptr)
	{

		OnPickUp.Broadcast(Character);
	}
}

void UTP_PickUpComponent::ConsumePickup()
{
	OnComponentBeginOverlap.RemoveAll(this);
}
