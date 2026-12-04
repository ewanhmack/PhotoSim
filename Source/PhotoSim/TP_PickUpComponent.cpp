#include "TP_PickUpComponent.h"
#include "Kismet/GameplayStatics.h"

UTP_PickUpComponent::UTP_PickUpComponent()
{

	SphereRadius = 32.f;
	PrimaryComponentTick.bCanEverTick = true;
}

void UTP_PickUpComponent::BeginPlay()
{
	Super::BeginPlay();

	OnComponentBeginOverlap.AddDynamic(this, &UTP_PickUpComponent::OnSphereBeginOverlap);
	OnComponentEndOverlap.AddDynamic(this, &UTP_PickUpComponent::OnSphereEndOverlap);

	// bStartWithTickEnabled is false at the class default here - unrelated to overlap detection,
	// which runs off the physics engine's movement sweeps, not TickComponent. Forced on anyway so
	// the proximity diagnostic below isn't blind.
	SetComponentTickEnabled(true);

	UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s trigger BeginPlay - world location %s, overlap events %s, tick enabled %s"),
		*GetOwner()->GetName(), *GetComponentLocation().ToString(),
		GetGenerateOverlapEvents() ? TEXT("ON") : TEXT("OFF"),
		IsComponentTickEnabled() ? TEXT("YES") : TEXT("NO"));

	TArray<AActor*> InitialOverlaps;
	GetOverlappingActors(InitialOverlaps);
	for (AActor* Overlapper : InitialOverlaps)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s already overlapping %s at BeginPlay"), *GetOwner()->GetName(), *Overlapper->GetName());
	}
}

void UTP_PickUpComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Temporary diagnostic: unconditional throttled heartbeat with full coordinates, so a tick
	// that never runs and a tick that runs but is further away than it looks are distinguishable.
	// Remove once the real bug behind the pickup-after-drop issue is found.
	DiagnosticLogAccumulator += DeltaTime;
	if (DiagnosticLogAccumulator < 1.f)
	{
		return;
	}
	DiagnosticLogAccumulator = 0.f;

	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const float Distance = FVector::Dist(GetComponentLocation(), PlayerPawn->GetActorLocation());
		UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s trigger (radius %.1f) at %s is %.1f units from player at %s, overlap events %s"),
			*GetOwner()->GetName(), SphereRadius, *GetComponentLocation().ToString(), Distance,
			*PlayerPawn->GetActorLocation().ToString(), GetGenerateOverlapEvents() ? TEXT("ON") : TEXT("OFF"));
	}
}

void UTP_PickUpComponent::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Temporary diagnostic: unconditional, so a broadcast that never fires and one that fires
	// with an actor the cast below rejects are distinguishable. Remove with the rest of the
	// [CameraDrop] diagnostics once the pickup bug is found.
	UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s OnSphereBeginOverlap fired, OtherActor %s, OtherComp %s, fromSweep %s"),
		*GetOwner()->GetName(), OtherActor != nullptr ? *OtherActor->GetName() : TEXT("NULL"),
		OtherComp != nullptr ? *OtherComp->GetName() : TEXT("NULL"), bFromSweep ? TEXT("true") : TEXT("false"));

	APhotoSimCharacter* Character = Cast<APhotoSimCharacter>(OtherActor);
	if(Character != nullptr)
	{

		OnPickUp.Broadcast(Character);
	}
}

void UTP_PickUpComponent::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	UE_LOG(LogTemp, Warning, TEXT("[CameraDrop] %s OnSphereEndOverlap fired, OtherActor %s"),
		*GetOwner()->GetName(), OtherActor != nullptr ? *OtherActor->GetName() : TEXT("NULL"));
}

void UTP_PickUpComponent::ConsumePickup()
{
	OnComponentBeginOverlap.RemoveAll(this);
}
