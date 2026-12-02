// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "TP_CameraComponent.h"
#include "PhotoSimCharacter.h"
#include "CameraPickup.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS

// Regression test for a bug where picking up the vintage film camera made it render ~17x too
// large on screen. BP_FilmCameraPickup scales its camera rig to 0.06 to compensate for an
// oversized imported mesh, which looks right sitting in the world - but
// UTP_CameraComponent::AttachCamera used EAttachmentRule::SnapToTarget for scale when attaching
// to the player, which resets relative scale to identity against the new parent and silently
// discarded that compensation. This calls the real AttachCamera() against a real spawned
// character, not a hand-copied stand-in, so an edit that reverts the attachment rule fails this
// test instead of only failing visually at pickup time.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCameraAttachPreservesRelativeScaleTest, "PhotoSim.TP_CameraComponent.AttachPreservesRelativeScale", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FCameraAttachPreservesRelativeScaleTest::RunTest(const FString& Parameters)
{
	UWorld* World = GWorld;
	if (!TestNotNull(TEXT("A valid world is available to spawn test actors into"), World))
	{
		return false;
	}

	APhotoSimCharacter* Character = World->SpawnActor<APhotoSimCharacter>();
	UTP_CameraComponent* CameraRig = NewObject<UTP_CameraComponent>(Character);
	CameraRig->RegisterComponent();

	// Mirrors BP_FilmCameraPickup's compensating scale for its oversized imported mesh.
	const float CompensatingScale = 0.06f;
	CameraRig->SetRelativeScale3D(FVector(CompensatingScale));

	const bool bAttached = CameraRig->AttachCamera(Character);
	TestTrue(TEXT("AttachCamera succeeds against a freshly spawned character"), bAttached);

	TestEqual(TEXT("AttachCamera preserves the rig's own relative scale instead of resetting it to identity"),
		CameraRig->GetRelativeScale3D(), FVector(CompensatingScale));

	Character->Destroy();

	return true;
}

// ApplyExposureSettings is protected; re-expose it so the test below can call it directly.
class UTestExposureCameraComponent : public UTP_CameraComponent
{
public:
	using UTP_CameraComponent::ApplyExposureSettings;
};

// Regression test for a bug where the film camera's viewfinder went black. Manual exposure mode
// converts Aperture/ShutterSpeed/ISO into a real-world EV100 and uses it as the brightness target
// (PostProcessEyeAdaptation.cpp) unless AutoExposureApplyPhysicalCameraExposure is off. The film
// body's realistic "sunny 16" values (f/4, 1/125s, ISO100 = ~EV11) computed a real-world-bright
// target against our non-physically-calibrated lighting, crushing the frame to black; the digital
// body's near-EV0 defaults happened not to trigger it. ApplyExposureSettings must always force that
// flag off so only ExposureCompensationEV governs brightness, regardless of body-specific values.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCameraExposureIgnoresPhysicalCameraFormulaTest, "PhotoSim.TP_CameraComponent.ExposureIgnoresPhysicalCameraFormula", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FCameraExposureIgnoresPhysicalCameraFormulaTest::RunTest(const FString& Parameters)
{
	UTestExposureCameraComponent* CameraRig = NewObject<UTestExposureCameraComponent>();

	// Mirrors BP_FilmCameraPickup's realistic daylight exposure values, the combo that went black.
	CameraRig->Aperture = 4.f;
	CameraRig->ShutterSpeed = 125.f;
	CameraRig->ISO = 100.f;
	CameraRig->ExposureCompensationEV = 8.f;

	FPostProcessSettings PPS;
	CameraRig->ApplyExposureSettings(PPS, false);

	TestTrue(TEXT("AutoExposureApplyPhysicalCameraExposure override is set"), PPS.bOverride_AutoExposureApplyPhysicalCameraExposure);
	TestFalse(TEXT("Physical camera exposure formula is disabled so Aperture/ShutterSpeed/ISO can't crush brightness"), PPS.AutoExposureApplyPhysicalCameraExposure);

	return true;
}

// Regression test for a bug where Current Camera was pointless to look at: picking up a second
// camera body while one was already equipped silently failed (AttachCamera's own guard refuses a
// second component), with no way to ever swap bodies. ACameraPickup::DropEquippedCamera is called
// before AttachCamera specifically to clear that guard; this exercises it directly against a real
// spawned character rather than only through the full pickup-actor flow.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCameraPickupSwapsAnAlreadyEquippedCameraTest, "PhotoSim.CameraPickup.DropEquippedCameraClearsTheWayForANewOne", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FCameraPickupSwapsAnAlreadyEquippedCameraTest::RunTest(const FString& Parameters)
{
	UWorld* World = GWorld;
	if (!TestNotNull(TEXT("A valid world is available to spawn test actors into"), World))
	{
		return false;
	}

	TArray<AActor*> PreExistingPickups;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), PreExistingPickups);

	APhotoSimCharacter* Character = World->SpawnActor<APhotoSimCharacter>();

	UTP_CameraComponent* FirstCamera = NewObject<UTP_CameraComponent>(Character);
	FirstCamera->RegisterComponent();
	TestTrue(TEXT("First camera attaches to a character with none equipped"), FirstCamera->AttachCamera(Character));

	UTP_CameraComponent* SecondCamera = NewObject<UTP_CameraComponent>(Character);
	SecondCamera->RegisterComponent();
	TestFalse(TEXT("A second camera can't attach while one is already equipped"), SecondCamera->AttachCamera(Character));

	ACameraPickup::DropEquippedCamera(Character);

	bool bStillHasACamera = Character->GetInstanceComponents().FindItemByClass<UTP_CameraComponent>();
	TestFalse(TEXT("DropEquippedCamera actually removed the first camera"), bStillHasACamera);

	TestTrue(TEXT("A new camera can now attach"), SecondCamera->AttachCamera(Character));

	Character->Destroy();

	// DropEquippedCamera above spawned a real dropped pickup into GWorld - clean it up so it
	// doesn't linger for every other test in this file that also shares GWorld.
	TArray<AActor*> AllPickups;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), AllPickups);
	for (AActor* Actor : AllPickups)
	{
		if (!PreExistingPickups.Contains(Actor))
		{
			Actor->Destroy();
		}
	}

	return true;
}

// Regression test for a bug where dropping and re-equipping a camera silently lost every
// per-body Blueprint tuning - not just the body mesh (an earlier, incomplete fix for that alone
// already shipped and still wasn't enough), but HipPose, ViewfinderPose, RaiseInterpSpeed, and
// anything else a Blueprint overrides. Root cause: DropEquippedCamera copied individual properties
// by hand (BodyDefinition, CameraComponent's own scale correction, Body's mesh) instead of the
// whole Blueprint, so every OTHER tuned property silently reverted to the generic base class's
// defaults. Fixed by spawning a fresh instance of the exact subclass the camera came from (see
// UTP_CameraComponent::SetEquippedPickupClass) instead of copying any individual property at all.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCameraPickupDropSpawnsTheSameSubclassTest, "PhotoSim.CameraPickup.DropEquippedCameraSpawnsTheSameSubclassAcrossConsecutiveSwaps", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FCameraPickupDropSpawnsTheSameSubclassTest::RunTest(const FString& Parameters)
{
	UWorld* World = GWorld;
	if (!TestNotNull(TEXT("A valid world is available to spawn test actors into"), World))
	{
		return false;
	}

	UClass* FilmClass = LoadClass<ACameraPickup>(nullptr, TEXT("/Game/BP_FilmCameraPickup.BP_FilmCameraPickup_C"));
	UClass* DigitalClass = LoadClass<ACameraPickup>(nullptr, TEXT("/Game/BP_CameraPickup.BP_CameraPickup_C"));
	if (!TestNotNull(TEXT("BP_FilmCameraPickup_C loads"), FilmClass) || !TestNotNull(TEXT("BP_CameraPickup_C loads"), DigitalClass))
	{
		return false;
	}

	// GWorld is shared with every other test in this file (several of which drop their own
	// ACameraPickup without cleaning it up), so this can't assume the world starts empty of them -
	// every check below diffs against whatever already existed before this test touched anything.
	TArray<AActor*> PreExistingPickups;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), PreExistingPickups);

	APhotoSimCharacter* Character = World->SpawnActor<APhotoSimCharacter>();

	// Mirrors what ACameraPickup::HandlePickUp itself does: equip a camera, then tell the
	// component which subclass it came from.
	UTP_CameraComponent* FilmCamera = NewObject<UTP_CameraComponent>(Character);
	FilmCamera->RegisterComponent();
	FilmCamera->AttachCamera(Character);
	FilmCamera->SetEquippedPickupClass(FilmClass);

	// Swap 1: first camera is dropped - should spawn a real BP_FilmCameraPickup instance.
	ACameraPickup::DropEquippedCamera(Character);

	TArray<AActor*> AllPickups;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), AllPickups);
	TArray<AActor*> NewPickups = AllPickups.FilterByPredicate([&PreExistingPickups](AActor* Actor) { return !PreExistingPickups.Contains(Actor); });
	TestEqual(TEXT("One new dropped pickup after the first swap"), NewPickups.Num(), 1);
	AActor* FirstDrop = NewPickups.Num() == 1 ? NewPickups[0] : nullptr;
	if (TestNotNull(TEXT("First drop exists"), FirstDrop))
	{
		TestTrue(TEXT("First drop is a real BP_FilmCameraPickup instance, not the generic base class"), FirstDrop->GetClass() == FilmClass);
	}

	UTP_CameraComponent* DigitalCamera = NewObject<UTP_CameraComponent>(Character);
	DigitalCamera->RegisterComponent();
	DigitalCamera->AttachCamera(Character);
	DigitalCamera->SetEquippedPickupClass(DigitalClass);

	// Swap 2 (the actual regression): this used to spawn the generic base ACameraPickup
	// regardless of which body it was, silently reverting every Blueprint-tuned property after
	// exactly one swap.
	ACameraPickup::DropEquippedCamera(Character);

	AllPickups.Reset();
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), AllPickups);
	NewPickups = AllPickups.FilterByPredicate([&PreExistingPickups](AActor* Actor) { return !PreExistingPickups.Contains(Actor); });
	TestEqual(TEXT("Two new dropped pickups after the second swap"), NewPickups.Num(), 2);

	AActor* SecondDrop = nullptr;
	for (AActor* Actor : NewPickups)
	{
		if (Actor != FirstDrop)
		{
			SecondDrop = Actor;
		}
	}
	if (TestNotNull(TEXT("Second drop exists"), SecondDrop))
	{
		TestTrue(TEXT("Second drop is a real BP_CameraPickup instance, not the generic base class or the first drop's class"), SecondDrop->GetClass() == DigitalClass);
	}

	Character->Destroy();
	for (AActor* Actor : NewPickups)
	{
		Actor->Destroy();
	}

	return true;
}

// Regression test for a bug where the held camera's own body mesh visually overlapped the
// player's view while aiming - ViewfinderPose deliberately sits the rig right up at the eye, and
// for a body whose mesh reaches far enough forward from its own origin (the vintage film body's
// oversized import margin especially), that read as the viewfinder "going black"/wrong, exactly
// as it would for any body mesh big enough. ToggleViewfinder now hides every PrimitiveComponent
// attached to the camera rig (Body, Screen) while aiming, since a real optical viewfinder puts
// your eye past the body entirely rather than up against it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FToggleViewfinderHidesTheBodyMeshTest, "PhotoSim.TP_CameraComponent.ToggleViewfinderHidesTheBodyMesh", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FToggleViewfinderHidesTheBodyMeshTest::RunTest(const FString& Parameters)
{
	UWorld* World = GWorld;
	if (!TestNotNull(TEXT("A valid world is available to spawn test actors into"), World))
	{
		return false;
	}

	APhotoSimCharacter* Character = World->SpawnActor<APhotoSimCharacter>();

	UTP_CameraComponent* CameraRig = NewObject<UTP_CameraComponent>(Character);
	CameraRig->RegisterComponent();
	TestTrue(TEXT("AttachCamera succeeds against a freshly spawned character"), CameraRig->AttachCamera(Character));

	// Mirrors ACameraPickup's Body/Screen setup - scene-attached children of the rig, not owned by it.
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(Character);
	Body->SetupAttachment(CameraRig);
	Body->RegisterComponent();

	TestTrue(TEXT("Body starts visible (not yet aiming)"), Body->IsVisible());

	CameraRig->ToggleViewfinder();
	TestTrue(TEXT("Now aiming"), CameraRig->bIsAiming);
	TestFalse(TEXT("Body hides once aiming, so it can't overlap the player's own view"), Body->IsVisible());

	CameraRig->ToggleViewfinder();
	TestFalse(TEXT("No longer aiming"), CameraRig->bIsAiming);
	TestTrue(TEXT("Body becomes visible again once the viewfinder is lowered"), Body->IsVisible());

	Character->Destroy();

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
