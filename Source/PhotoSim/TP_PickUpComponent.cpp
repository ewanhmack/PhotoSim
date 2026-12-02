// Copyright Epic Games, Inc. All Rights Reserved.

#include "TP_PickUpComponent.h"

UTP_PickUpComponent::UTP_PickUpComponent()
{
	// Setup the Sphere Collision
	SphereRadius = 32.f;
}

void UTP_PickUpComponent::BeginPlay()
{
	Super::BeginPlay();

	// Temporary diagnostic for the camera-swap pickup-not-retriggering bug - remove once closed.
	UE_LOG(LogTemp, Warning, TEXT("[PickupDiag] BeginPlay: this=%s (owner=%s) CollisionEnabled=%d CollisionProfile=%s SphereRadius=%.1f"),
		*GetName(), *GetNameSafe(GetOwner()), (int32)GetCollisionEnabled(), *GetCollisionProfileName().ToString(), GetUnscaledSphereRadius());

	// Register our Overlap Event
	OnComponentBeginOverlap.AddDynamic(this, &UTP_PickUpComponent::OnSphereBeginOverlap);
}

void UTP_PickUpComponent::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Temporary diagnostic for the camera-swap pickup-not-retriggering bug - remove once closed.
	UE_LOG(LogTemp, Warning, TEXT("[PickupDiag] OnSphereBeginOverlap: this=%s (owner=%s) OtherActor=%s IsCharacter=%d"),
		*GetName(), *GetNameSafe(GetOwner()), *GetNameSafe(OtherActor), Cast<APhotoSimCharacter>(OtherActor) != nullptr);

	// Checking if it is a First Person Character overlapping
	APhotoSimCharacter* Character = Cast<APhotoSimCharacter>(OtherActor);
	if(Character != nullptr)
	{
		// Notify that the actor is being picked up. Does NOT unregister itself here - a handler
		// that declines the pickup (see ConsumePickup's own comment) needs overlapping again to
		// still re-trigger this.
		OnPickUp.Broadcast(Character);
	}
}

void UTP_PickUpComponent::ConsumePickup()
{
	OnComponentBeginOverlap.RemoveAll(this);
}
