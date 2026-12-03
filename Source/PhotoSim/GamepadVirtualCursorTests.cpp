#include "Misc/AutomationTest.h"
#include "GamepadVirtualCursorComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursorClampLeavesInBoundsValueUnchangedTest, "PhotoSim.GamepadCursor.ClampLeavesInBoundsValueUnchanged", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FCursorClampLeavesInBoundsValueUnchangedTest::RunTest(const FString& Parameters)
{
	const FVector2D Clamped = UGamepadVirtualCursorComponent::ClampToViewport(FVector2D(500.f, 300.f), FVector2D(1920.f, 1080.f));
	TestEqual(TEXT("A position already inside the viewport is left unchanged"), Clamped, FVector2D(500.f, 300.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursorClampStopsAtViewportEdgesTest, "PhotoSim.GamepadCursor.ClampStopsAtViewportEdges", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FCursorClampStopsAtViewportEdgesTest::RunTest(const FString& Parameters)
{
	const FVector2D Clamped = UGamepadVirtualCursorComponent::ClampToViewport(FVector2D(-50.f, 5000.f), FVector2D(1920.f, 1080.f));
	TestEqual(TEXT("A position past the top-left is clamped to (0, viewport height)"), Clamped, FVector2D(0.f, 1080.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursorClampHandlesZeroViewportTest, "PhotoSim.GamepadCursor.ClampHandlesZeroSizedViewport", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FCursorClampHandlesZeroViewportTest::RunTest(const FString& Parameters)
{
	const FVector2D Clamped = UGamepadVirtualCursorComponent::ClampToViewport(FVector2D(100.f, 100.f), FVector2D::ZeroVector);
	TestEqual(TEXT("A degenerate zero-sized viewport clamps everything to the origin, not a negative range"), Clamped, FVector2D::ZeroVector);
	return true;
}

#endif
