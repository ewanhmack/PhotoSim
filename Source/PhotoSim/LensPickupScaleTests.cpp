#include "Misc/AutomationTest.h"
#include "LensPickup.h"
#include "LensGridInventoryComponent.h"
#include "PhotoSimCharacter.h"
#include "Engine/World.h"

#if WITH_DEV_AUTOMATION_TESTS

// HandlePickUp is protected and non-virtual; Blueprint subclasses of ALensPickup never override
// it. This accessor has identical layout to ALensPickup (adds nothing), so a same-address
// reinterpret_cast of any ALensPickup-derived instance through it is safe and calls the one real
// implementation.
class ALensPickupTestAccess : public ALensPickup
{
public:
	using ALensPickup::HandlePickUp;
	void ClearPickupTriggerForTest() { PickupTrigger = nullptr; }
};

// Every ALensPickup actually placed in L_PhotoVillage loses its serialized PickupTrigger
// reference (confirmed via editor script: 15 of 15 placed instances have PickupTrigger == null,
// even though the native UTP_PickUpComponent subobject genuinely exists and is still findable by
// class) - the same defect class as ACameraPickup's PickupTrigger, but here it hits native
// placed-in-level instances too, not just Blueprint-spawned ones. HandlePickUp used to call
// PickupTrigger->ConsumePickup() unconditionally, crashing with an access violation the moment a
// player picked up any lens in the actual level.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensPickupSurvivesNullPickupTriggerTest, "PhotoSim.LensPickup.HandlePickUpRecoversFromNullPickupTriggerReference", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLensPickupSurvivesNullPickupTriggerTest::RunTest(const FString& Parameters)
{
	UWorld* World = GWorld;
	if (!TestNotNull(TEXT("A valid world is available to spawn test actors into"), World))
	{
		return false;
	}

	APhotoSimCharacter* Character = World->SpawnActor<APhotoSimCharacter>();
	ALensPickup* Pickup = World->SpawnActor<ALensPickup>();
	if (!TestNotNull(TEXT("Lens pickup spawns"), Pickup))
	{
		Character->Destroy();
		return false;
	}

	FLensDefinition Definition;
	Definition.Name = FText::FromString(TEXT("Test Lens"));
	Pickup->LensDefinition = Definition;

	// Reproduce the real defect: force the same null PickupTrigger that every placed-in-level
	// instance actually has, rather than relying on a fresh spawn's native construction, which
	// would never exhibit it.
	ALensPickupTestAccess* const TestPickup = reinterpret_cast<ALensPickupTestAccess*>(Pickup);
	TestPickup->ClearPickupTriggerForTest();

	TestPickup->HandlePickUp(Character);

	ULensGridInventoryComponent* LensInventory = Character->GetLensInventoryComponent();
	TArray<FGuid> OwnedLensIds;
	if (LensInventory != nullptr)
	{
		LensInventory->GetAllLensIds(OwnedLensIds);
	}
	TestEqual(TEXT("The lens is added to the character's inventory despite the null PickupTrigger reference"), OwnedLensIds.Num(), 1);

	TestTrue(TEXT("The pickup actor is destroyed once consumed, same as a healthy PickupTrigger reference"), !IsValid(Pickup));

	Character->Destroy();

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensPickupScaleAtMinFocalLengthTest, "PhotoSim.LensPickup.ScaleAtMinFocalLengthIsMinScale", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLensPickupScaleAtMinFocalLengthTest::RunTest(const FString& Parameters)
{
	const float Scale = ALensPickup::ComputeLengthScaleForFocalLength(ALensPickup::MinCatalogFocalLengthMM);
	TestEqual(TEXT("14mm (the catalog's shortest lens) maps to MinLengthScale"), Scale, ALensPickup::MinLengthScale);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensPickupScaleAtMaxFocalLengthTest, "PhotoSim.LensPickup.ScaleAtMaxFocalLengthIsMaxScale", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLensPickupScaleAtMaxFocalLengthTest::RunTest(const FString& Parameters)
{
	const float Scale = ALensPickup::ComputeLengthScaleForFocalLength(ALensPickup::MaxCatalogFocalLengthMM);
	TestEqual(TEXT("400mm (the catalog's longest lens) maps to MaxLengthScale"), Scale, ALensPickup::MaxLengthScale);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensPickupScaleAtMidpointTest, "PhotoSim.LensPickup.ScaleInterpolatesLinearly", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLensPickupScaleAtMidpointTest::RunTest(const FString& Parameters)
{
	const float MidpointFocalLength = (ALensPickup::MinCatalogFocalLengthMM + ALensPickup::MaxCatalogFocalLengthMM) / 2.f;
	const float Scale = ALensPickup::ComputeLengthScaleForFocalLength(MidpointFocalLength);
	const float ExpectedMidpointScale = (ALensPickup::MinLengthScale + ALensPickup::MaxLengthScale) / 2.f;

	TestTrue(TEXT("Halfway between the catalog's focal length extremes gives halfway between the scale extremes"),
		FMath::IsNearlyEqual(Scale, ExpectedMidpointScale, 0.001f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensPickupScaleClampsBelowRangeTest, "PhotoSim.LensPickup.ScaleClampsBelowMinFocalLength", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLensPickupScaleClampsBelowRangeTest::RunTest(const FString& Parameters)
{
	const float Scale = ALensPickup::ComputeLengthScaleForFocalLength(ALensPickup::MinCatalogFocalLengthMM - 10.f);
	TestEqual(TEXT("A focal length narrower than the catalog's shortest lens still clamps to MinLengthScale"), Scale, ALensPickup::MinLengthScale);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensPickupScaleClampsAboveRangeTest, "PhotoSim.LensPickup.ScaleClampsAboveMaxFocalLength", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLensPickupScaleClampsAboveRangeTest::RunTest(const FString& Parameters)
{
	const float Scale = ALensPickup::ComputeLengthScaleForFocalLength(ALensPickup::MaxCatalogFocalLengthMM + 200.f);
	TestEqual(TEXT("A focal length longer than the catalog's longest lens still clamps to MaxLengthScale"), Scale, ALensPickup::MaxLengthScale);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLensPickupScaleIsMonotonicTest, "PhotoSim.LensPickup.ScaleGrowsWithFocalLength", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLensPickupScaleIsMonotonicTest::RunTest(const FString& Parameters)
{
	const float ScaleAt24mm = ALensPickup::ComputeLengthScaleForFocalLength(24.f);
	const float ScaleAt200mm = ALensPickup::ComputeLengthScaleForFocalLength(200.f);
	const float ScaleAt400mm = ALensPickup::ComputeLengthScaleForFocalLength(400.f);

	TestTrue(TEXT("A longer lens never renders smaller than a shorter one"), ScaleAt24mm < ScaleAt200mm && ScaleAt200mm < ScaleAt400mm);

	return true;
}

#endif
