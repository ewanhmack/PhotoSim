#include "TP_PickUpComponent.h"

UTP_PickUpComponent::UTP_PickUpComponent()
{

	SphereRadius = 32.f;
}

void UTP_PickUpComponent::BeginPlay()
{
	Super::BeginPlay();

	OnComponentBeginOverlap.AddDynamic(this, &UTP_PickUpComponent::OnSphereBeginOverlap);
	OnComponentEndOverlap.AddDynamic(this, &UTP_PickUpComponent::OnSphereEndOverlap);
}

void UTP_PickUpComponent::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APhotoSimCharacter* Character = Cast<APhotoSimCharacter>(OtherActor);
	if(Character != nullptr)
	{

		OnPickUp.Broadcast(Character);
	}
}

void UTP_PickUpComponent::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
}

void UTP_PickUpComponent::ConsumePickup()
{
	OnComponentBeginOverlap.RemoveAll(this);
}
