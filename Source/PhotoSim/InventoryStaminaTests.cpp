#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "StaminaComponent.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"

namespace
{

	void TickActorComponent(UActorComponent* Component, float DeltaTime)
	{
		Component->TickComponent(DeltaTime, LEVELTICK_All, nullptr);
	}
}

BEGIN_DEFINE_SPEC(FInventoryStaminaSpec, "PhotoSim", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
	UWorld* TestWorld = nullptr;
	AActor* TestActor = nullptr;
	UInventoryComponent* Inventory = nullptr;
	UStaminaComponent* Stamina = nullptr;

	TUniquePtr<FScopedAllowAbstractClassAllocation> AbstractAllocationGuard;
END_DEFINE_SPEC(FInventoryStaminaSpec)

void FInventoryStaminaSpec::Define()
{
	BeforeEach([this]()
	{

		AbstractAllocationGuard = MakeUnique<FScopedAllowAbstractClassAllocation>();

		TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
		TestActor = TestWorld->SpawnActor<AActor>();
		Inventory = NewObject<UInventoryComponent>(TestActor);
		Inventory->RegisterComponent();
		Stamina = NewObject<UStaminaComponent>(TestActor);
		Stamina->RegisterComponent();
		TestActor->DispatchBeginPlay();
	});

	AfterEach([this]()
	{
		if (TestWorld != nullptr)
		{
			TestWorld->DestroyWorld(false);
			TestWorld = nullptr;
		}
		TestActor = nullptr;
		Inventory = nullptr;
		Stamina = nullptr;
		AbstractAllocationGuard.Reset();
	});

	Describe("Inventory", [this]()
	{
		It("WeightSumsAcrossMultipleSources", [this]()
		{
			UObject* SourceA = NewObject<UObject>(TestActor);
			UObject* SourceB = NewObject<UObject>(TestActor);

			Inventory->RegisterWeight(SourceA, 2.f);
			Inventory->RegisterWeight(SourceB, 3.5f);

			TestEqual(TEXT("Total weight sums all registered sources"), Inventory->GetTotalWeightKG(), 5.5f);
		});

		It("ReRegisteringSameSourceOverwrites", [this]()
		{
			UObject* Source = NewObject<UObject>(TestActor);

			Inventory->RegisterWeight(Source, 2.f);
			Inventory->RegisterWeight(Source, 5.f);

			TestEqual(TEXT("Re-registering overwrites rather than adding"), Inventory->GetTotalWeightKG(), 5.f);
		});

		It("UnregisteringRemovesSource", [this]()
		{
			UObject* SourceA = NewObject<UObject>(TestActor);
			UObject* SourceB = NewObject<UObject>(TestActor);

			Inventory->RegisterWeight(SourceA, 2.f);
			Inventory->RegisterWeight(SourceB, 3.f);
			Inventory->UnregisterWeight(SourceA);

			TestEqual(TEXT("Unregistering drops that source's contribution"), Inventory->GetTotalWeightKG(), 3.f);
		});

		It("OnWeightChangedFiresOnlyOnActualChange", [this]()
		{
			UObject* Source = NewObject<UObject>(TestActor);

			int32 FireCount = 0;
			Inventory->OnWeightChanged.AddLambda([&FireCount](float) { ++FireCount; });

			Inventory->RegisterWeight(Source, 4.f);
			TestEqual(TEXT("Broadcasts once when total actually changes"), FireCount, 1);

			Inventory->RegisterWeight(Source, 4.f);
			TestEqual(TEXT("Does not broadcast again for a no-op re-register"), FireCount, 1);

			Inventory->UnregisterWeight(Source);
			TestEqual(TEXT("Broadcasts again once the total changes back down"), FireCount, 2);
		});
	});

	Describe("Stamina", [this]()
	{
		It("DrainsWhileSprinting", [this]()
		{
			Stamina->NotifySprintStarted();
			TickActorComponent(Stamina, 1.f);

			TestEqual(TEXT("Drains by DrainPerSecondSprinting * DeltaTime at the default x1 weight multiplier"),
				Stamina->CurrentStamina, Stamina->MaxStamina - Stamina->DrainPerSecondSprinting);
		});

		It("RegeneratesAfterDelayOnceStopped", [this]()
		{
			Stamina->CurrentStamina = 50.f;
			Stamina->NotifySprintStopped();

			TickActorComponent(Stamina, 1.f);
			TestEqual(TEXT("No regen yet - still inside RegenDelayAfterSprint"), Stamina->CurrentStamina, 50.f);

			TickActorComponent(Stamina, 1.f);
			TestEqual(TEXT("Regens once the delay has elapsed"), Stamina->CurrentStamina, 50.f + Stamina->RegenPerSecond * 1.f);
		});

		It("CanStartSprintingGatesAtThreshold", [this]()
		{
			Stamina->CurrentStamina = Stamina->MinStaminaToStartSprint - 1.f;
			TestFalse(TEXT("Below the threshold, a new sprint can't start"), Stamina->CanStartSprinting());

			Stamina->CurrentStamina = Stamina->MinStaminaToStartSprint;
			TestTrue(TEXT("At or above the threshold, a new sprint can start"), Stamina->CanStartSprinting());
		});

		It("OnExhaustedFiresExactlyOnceCrossingZero", [this]()
		{
			int32 ExhaustedCount = 0;
			Stamina->OnExhausted.AddLambda([&ExhaustedCount]() { ++ExhaustedCount; });

			Stamina->NotifySprintStarted();

			TickActorComponent(Stamina, 10.f);
			TestEqual(TEXT("Fires once on the frame stamina hits exactly zero"), ExhaustedCount, 1);
			TestEqual(TEXT("Clamped to zero, not negative"), Stamina->CurrentStamina, 0.f);

			TickActorComponent(Stamina, 1.f);
			TickActorComponent(Stamina, 1.f);
			TestEqual(TEXT("Does not fire again while sitting at zero"), ExhaustedCount, 1);
		});

		It("WeightCoupledDrainScalesWithCurve", [this]()
		{
			FRichCurve* Curve = Stamina->WeightToDrainMultiplierCurve.GetRichCurve();
			Curve->Reset();
			Curve->AddKey(0.f, 1.f);
			Curve->AddKey(10.f, 3.f);

			UObject* HeavyKit = NewObject<UObject>(TestActor);
			Inventory->RegisterWeight(HeavyKit, 10.f);

			Stamina->NotifySprintStarted();
			TickActorComponent(Stamina, 1.f);

			TestEqual(TEXT("Drain is multiplied by the curve's value at the current carried weight"),
				Stamina->CurrentStamina, Stamina->MaxStamina - Stamina->DrainPerSecondSprinting * 3.f);
		});
	});
}

#endif
