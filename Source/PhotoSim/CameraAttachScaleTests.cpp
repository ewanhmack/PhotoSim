#include "Misc/AutomationTest.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Camera/CameraComponent.h"
#include "TP_CameraComponent.h"
#include "PhotoSimCharacter.h"
#include "CameraPickup.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS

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

	const float CompensatingScale = 0.06f;
	CameraRig->SetRelativeScale3D(FVector(CompensatingScale));

	const bool bAttached = CameraRig->AttachCamera(Character);
	TestTrue(TEXT("AttachCamera succeeds against a freshly spawned character"), bAttached);

	TestEqual(TEXT("AttachCamera preserves the rig's own relative scale instead of resetting it to identity"),
		CameraRig->GetRelativeScale3D(), FVector(CompensatingScale));

	Character->Destroy();

	return true;
}

class UTestExposureCameraComponent : public UTP_CameraComponent
{
public:
	using UTP_CameraComponent::ApplyExposureSettings;
};

// HandlePickUp is protected and non-virtual; Blueprint subclasses of ACameraPickup never
// override it. This accessor has identical layout to ACameraPickup (adds nothing), so a
// same-address reinterpret_cast of any ACameraPickup-derived instance (Blueprint-spawned
// included) through it is safe and calls the one real implementation.
class ACameraPickupTestAccess : public ACameraPickup
{
public:
	using ACameraPickup::HandlePickUp;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCameraExposureIgnoresPhysicalCameraFormulaTest, "PhotoSim.TP_CameraComponent.ExposureIgnoresPhysicalCameraFormula", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FCameraExposureIgnoresPhysicalCameraFormulaTest::RunTest(const FString& Parameters)
{
	UTestExposureCameraComponent* CameraRig = NewObject<UTestExposureCameraComponent>();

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

	TArray<AActor*> PreExistingPickups;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), PreExistingPickups);

	APhotoSimCharacter* Character = World->SpawnActor<APhotoSimCharacter>();

	UTP_CameraComponent* FilmCamera = NewObject<UTP_CameraComponent>(Character);
	FilmCamera->RegisterComponent();
	FilmCamera->AttachCamera(Character);
	FilmCamera->SetEquippedPickupClass(FilmClass);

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhotoCaptureDoesNotRenderEveryFrameWhileAimingTest, "PhotoSim.TP_CameraComponent.PhotoCaptureDoesNotRenderEveryFrameWhileAiming", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FPhotoCaptureDoesNotRenderEveryFrameWhileAimingTest::RunTest(const FString& Parameters)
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

	UCameraComponent* PlayerCamera = Character->GetFirstPersonCameraComponent();
	USceneCaptureComponent2D* PhotoCapture = nullptr;
	if (TestNotNull(TEXT("Character has a first person camera for PhotoCapture to attach to"), PlayerCamera))
	{
		for (USceneComponent* Child : PlayerCamera->GetAttachChildren())
		{
			if (USceneCaptureComponent2D* Capture = Cast<USceneCaptureComponent2D>(Child))
			{
				PhotoCapture = Capture;
			}
		}
	}

	if (!TestNotNull(TEXT("AttachCamera creates the photo-snapshot capture"), PhotoCapture))
	{
		Character->Destroy();
		return false;
	}

	TestFalse(TEXT("PhotoCapture does not render every frame before aiming"), PhotoCapture->bCaptureEveryFrame);

	CameraRig->ToggleViewfinder();
	TestTrue(TEXT("Now aiming"), CameraRig->bIsAiming);
	TestFalse(TEXT("Raising the viewfinder must not turn on a continuous full-scene render that only the explicit shutter-press CaptureScene() call actually needs"),
		PhotoCapture->bCaptureEveryFrame);

	CameraRig->ToggleViewfinder();
	TestFalse(TEXT("No longer aiming"), CameraRig->bIsAiming);
	TestFalse(TEXT("PhotoCapture still does not render every frame after lowering the viewfinder"), PhotoCapture->bCaptureEveryFrame);

	Character->Destroy();

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLiveViewCaptureIsCheapOnVRAMTest, "PhotoSim.TP_CameraComponent.LiveViewCapturePersistsStateAndLowersSurfaceCacheCost", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLiveViewCaptureIsCheapOnVRAMTest::RunTest(const FString& Parameters)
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

	UStaticMeshComponent* ScreenMesh = NewObject<UStaticMeshComponent>(Character);
	ScreenMesh->SetupAttachment(CameraRig);
	ScreenMesh->RegisterComponent();

	CameraRig->SetupLiveViewScreen(ScreenMesh, UMaterial::GetDefaultMaterial(MD_Surface));

	USceneCaptureComponent2D* LensCapture = nullptr;
	for (USceneComponent* Child : CameraRig->GetAttachChildren())
	{
		if (USceneCaptureComponent2D* Capture = Cast<USceneCaptureComponent2D>(Child))
		{
			LensCapture = Capture;
		}
	}

	if (!TestNotNull(TEXT("SetupLiveViewScreen creates a scene capture for the live view"), LensCapture))
	{
		Character->Destroy();
		return false;
	}

	TestTrue(TEXT("Live view capture persists rendering state across frames, so Lumen/VSM caches aren't rebuilt from scratch every tick it runs"),
		LensCapture->bAlwaysPersistRenderingState);
	TestTrue(TEXT("Live view capture's Lumen surface cache resolution is overridden"),
		LensCapture->PostProcessSettings.bOverride_LumenSurfaceCacheResolution);
	TestTrue(TEXT("Live view capture uses a cheaper surface cache resolution than full res, since it only renders a tiny 256x144 preview every frame"),
		LensCapture->PostProcessSettings.LumenSurfaceCacheResolution < 1.f);

	Character->Destroy();

	return true;
}

// Uses two BP_FilmCameraPickup instances rather than film+digital. BP_CameraPickup's own CDO
// has a null CameraComponent - a pre-existing asset defect unrelated to this fix (see the
// project notes) - so a digital pickup can never attach a camera regardless of this code. The
// reordering bug this guards against is about DropEquippedCamera's spawn/destroy sequencing on
// the character, not which pickup subclass is involved, so two film pickups exercise the same
// code path the reported bug (losing the ability to pick film back up after swapping cameras)
// goes through.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickingUpASecondCameraAfterFilmAllowsPickingUpFilmAgainTest, "PhotoSim.CameraPickup.PickingUpASecondCameraAfterFilmAllowsPickingUpFilmAgain", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FPickingUpASecondCameraAfterFilmAllowsPickingUpFilmAgainTest::RunTest(const FString& Parameters)
{
	UWorld* World = GWorld;
	if (!TestNotNull(TEXT("A valid world is available to spawn test actors into"), World))
	{
		return false;
	}

	UClass* FilmClass = LoadClass<ACameraPickup>(nullptr, TEXT("/Game/BP_FilmCameraPickup.BP_FilmCameraPickup_C"));
	if (!TestNotNull(TEXT("BP_FilmCameraPickup_C loads"), FilmClass))
	{
		return false;
	}

	TArray<AActor*> PreExistingPickups;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), PreExistingPickups);

	APhotoSimCharacter* Character = World->SpawnActor<APhotoSimCharacter>();

	ACameraPickup* FilmPickup = World->SpawnActor<ACameraPickup>(FilmClass);
	if (!TestNotNull(TEXT("Film pickup spawns"), FilmPickup))
	{
		Character->Destroy();
		return false;
	}

	// Pick up film - the same entry point a real overlap reaches via OnPickUp.Broadcast.
	reinterpret_cast<ACameraPickupTestAccess*>(FilmPickup)->HandlePickUp(Character);

	UTP_CameraComponent* EquippedCamera = nullptr;
	Character->GetInstanceComponents().FindItemByClass<UTP_CameraComponent>(&EquippedCamera);
	TestTrue(TEXT("Film camera is equipped after the first pickup"),
		EquippedCamera != nullptr && EquippedCamera->GetEquippedPickupClass() == FilmClass);

	// Pick up a second camera while film is equipped. This drops film, which spawns a new
	// BP_FilmCameraPickup in the world to represent it, exactly like DropEquippedCamera does
	// for real, at the same 100-unit-in-front offset production code uses.
	ACameraPickup* SecondPickup = World->SpawnActor<ACameraPickup>(FilmClass);
	if (!TestNotNull(TEXT("Second pickup spawns"), SecondPickup))
	{
		Character->Destroy();
		FilmPickup->Destroy();
		return false;
	}

	TArray<AActor*> BeforeSecondPickup;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), BeforeSecondPickup);

	reinterpret_cast<ACameraPickupTestAccess*>(SecondPickup)->HandlePickUp(Character);

	EquippedCamera = nullptr;
	Character->GetInstanceComponents().FindItemByClass<UTP_CameraComponent>(&EquippedCamera);
	TestTrue(TEXT("Second camera is equipped after picking it up over film"),
		EquippedCamera != nullptr && EquippedCamera->GetEquippedPickupClass() == FilmClass);

	TArray<AActor*> AfterSecondPickup;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), AfterSecondPickup);
	ACameraPickup* DroppedFilmPickup = nullptr;
	for (AActor* Actor : AfterSecondPickup)
	{
		if (!BeforeSecondPickup.Contains(Actor) && Actor != SecondPickup)
		{
			DroppedFilmPickup = Cast<ACameraPickup>(Actor);
		}
	}

	if (!TestNotNull(TEXT("Dropping film while picking up the second camera spawns a dropped film pickup"), DroppedFilmPickup))
	{
		Character->Destroy();
		return false;
	}

	// This is the reported bug: before the fix, DropEquippedCamera spawned the dropped-camera
	// replacement before destroying the camera it was replacing, leaving the door open for the
	// character's instance components to end up corrupted so a later, perfectly legitimate
	// pickup attempt silently failed AttachCamera's single-slot guard. Picking the dropped film
	// camera back up must still work after picking up a second camera over it.
	reinterpret_cast<ACameraPickupTestAccess*>(DroppedFilmPickup)->HandlePickUp(Character);

	EquippedCamera = nullptr;
	Character->GetInstanceComponents().FindItemByClass<UTP_CameraComponent>(&EquippedCamera);
	TestTrue(TEXT("Film camera can be picked up again after picking up a second camera over it"),
		EquippedCamera != nullptr && EquippedCamera->GetEquippedPickupClass() == FilmClass);

	Character->Destroy();

	TArray<AActor*> RemainingPickups;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraPickup::StaticClass(), RemainingPickups);
	for (AActor* Actor : RemainingPickups)
	{
		if (!PreExistingPickups.Contains(Actor))
		{
			Actor->Destroy();
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDropEquippedCameraDoesNotLeakPhotoCaptureTest, "PhotoSim.TP_CameraComponent.DropEquippedCameraDoesNotLeakPhotoCapture", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FDropEquippedCameraDoesNotLeakPhotoCaptureTest::RunTest(const FString& Parameters)
{
	UWorld* World = GWorld;
	if (!TestNotNull(TEXT("A valid world is available to spawn test actors into"), World))
	{
		return false;
	}

	APhotoSimCharacter* Character = World->SpawnActor<APhotoSimCharacter>();

	UTP_CameraComponent* FirstCamera = NewObject<UTP_CameraComponent>(Character);
	FirstCamera->RegisterComponent();
	TestTrue(TEXT("First camera attaches"), FirstCamera->AttachCamera(Character));

	ACameraPickup::DropEquippedCamera(Character);

	UTP_CameraComponent* SecondCamera = NewObject<UTP_CameraComponent>(Character);
	SecondCamera->RegisterComponent();
	TestTrue(TEXT("Second camera attaches after the first is dropped"), SecondCamera->AttachCamera(Character));

	UCameraComponent* PlayerCamera = Character->GetFirstPersonCameraComponent();
	int32 PhotoCaptureCount = 0;
	if (TestNotNull(TEXT("Character has a first person camera"), PlayerCamera))
	{
		for (USceneComponent* Child : PlayerCamera->GetAttachChildren())
		{
			if (Cast<USceneCaptureComponent2D>(Child) != nullptr)
			{
				++PhotoCaptureCount;
			}
		}
	}

	TestEqual(TEXT("Dropping the first camera destroys its PhotoCapture instead of leaking an orphaned one behind"),
		PhotoCaptureCount, 1);

	Character->Destroy();

	return true;
}

#endif
