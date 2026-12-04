#include "PhotoObjectiveArea.h"
#include "PhotoSubjectComponent.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"

APhotoObjectiveArea::APhotoObjectiveArea()
{
	PrimaryActorTick.bCanEverTick = false;

	AreaVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("AreaVolume"));
	RootComponent = AreaVolume;
	AreaVolume->SetBoxExtent(FVector(150.f, 150.f, 100.f));

	AreaVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PhotoSubject = CreateDefaultSubobject<UPhotoSubjectComponent>(TEXT("PhotoSubject"));
	PhotoSubject->DisplayName = FText::FromString(TEXT("Objective"));

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootComponent);
	Label->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(32.f);
	Label->SetText(PhotoSubject->DisplayName);
	Label->SetHiddenInGame(true);
}

void APhotoObjectiveArea::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (Label != nullptr && PhotoSubject != nullptr)
	{
		Label->SetText(PhotoSubject->DisplayName);
		Label->SetHiddenInGame(!bShowLabelInGame);
	}
}

bool APhotoObjectiveArea::TryCaptureFromActor(const AActor* HitActor)
{
	if (PhotoSubject == nullptr || PhotoSubject->bIsCaptured)
	{
		return false;
	}

	if (HitActor == nullptr || SubjectTag.IsNone() || !HitActor->Tags.Contains(SubjectTag))
	{
		return false;
	}

	return PhotoSubject->TryCapture();
}
