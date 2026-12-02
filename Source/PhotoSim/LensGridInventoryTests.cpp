// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LensGridInventoryComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
	FLensDefinition MakeLens(const TArray<FIntPoint>& ShapeCells, const TCHAR* Name = TEXT("Test Lens"))
	{
		FLensDefinition Lens;
		Lens.Name = FText::FromString(Name);
		Lens.ShapeCells = ShapeCells;
		return Lens;
	}

	/** A plain Width x Height rectangle, for tests that don't care about irregular shapes specifically. */
	TArray<FIntPoint> MakeRect(int32 Width, int32 Height)
	{
		TArray<FIntPoint> Cells;
		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				Cells.Add(FIntPoint(X, Y));
			}
		}
		return Cells;
	}
}

BEGIN_DEFINE_SPEC(FLensGridInventorySpec, "PhotoSim", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
	UWorld* TestWorld = nullptr;
	AActor* TestActor = nullptr;
	ULensGridInventoryComponent* Inventory = nullptr;

	TUniquePtr<FScopedAllowAbstractClassAllocation> AbstractAllocationGuard;
END_DEFINE_SPEC(FLensGridInventorySpec)

void FLensGridInventorySpec::Define()
{
	BeforeEach([this]()
	{
		AbstractAllocationGuard = MakeUnique<FScopedAllowAbstractClassAllocation>();

		TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
		TestActor = TestWorld->SpawnActor<AActor>();
		Inventory = NewObject<ULensGridInventoryComponent>(TestActor);
		Inventory->RegisterComponent();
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
		AbstractAllocationGuard.Reset();
	});

	Describe("RotateShape (pure)", [this]()
	{
		It("ZeroStepsReturnsTheSameCells", [this]()
		{
			const TArray<FIntPoint> Cells = { FIntPoint(0, 0), FIntPoint(1, 0) };
			const TArray<FIntPoint> Rotated = ULensGridInventoryComponent::RotateShape(Cells, 0);
			TestEqual(TEXT("Same cell count"), Rotated.Num(), 2);
			TestTrue(TEXT("Contains (0,0)"), Rotated.Contains(FIntPoint(0, 0)));
			TestTrue(TEXT("Contains (1,0)"), Rotated.Contains(FIntPoint(1, 0)));
		});

		It("RotatesAnLShapeClockwiseAndRenormalizes", [this]()
		{
			// TelephotoHood: 2 wide at the top, narrowing to 1 wide - see ULensJSONImporter.
			const TArray<FIntPoint> Hood = { FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(0, 2) };
			const TArray<FIntPoint> Rotated = ULensGridInventoryComponent::RotateShape(Hood, 1);

			TestEqual(TEXT("Same number of cells survives rotation"), Rotated.Num(), Hood.Num());
			TestTrue(TEXT("(0,0)"), Rotated.Contains(FIntPoint(0, 0)));
			TestTrue(TEXT("(1,0)"), Rotated.Contains(FIntPoint(1, 0)));
			TestTrue(TEXT("(2,0)"), Rotated.Contains(FIntPoint(2, 0)));
			TestTrue(TEXT("(2,1)"), Rotated.Contains(FIntPoint(2, 1)));
		});

		It("FourStepsReturnsToTheOriginalShape", [this]()
		{
			const TArray<FIntPoint> Hood = { FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(0, 2) };
			const TArray<FIntPoint> Rotated = ULensGridInventoryComponent::RotateShape(Hood, 4);
			TestEqual(TEXT("Same cell count"), Rotated.Num(), Hood.Num());
			for (const FIntPoint& Cell : Hood)
			{
				TestTrue(TEXT("Every original cell is back"), Rotated.Contains(Cell));
			}
		});

		It("NegativeStepsWrapTheSameAsPositive", [this]()
		{
			const TArray<FIntPoint> Cells = { FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1) };
			const TArray<FIntPoint> RotatedPositive = ULensGridInventoryComponent::RotateShape(Cells, 1);
			const TArray<FIntPoint> RotatedNegative = ULensGridInventoryComponent::RotateShape(Cells, -3);
			TestEqual(TEXT("Same cell count"), RotatedPositive.Num(), RotatedNegative.Num());
			for (const FIntPoint& Cell : RotatedPositive)
			{
				TestTrue(TEXT("-3 steps matches +1 step"), RotatedNegative.Contains(Cell));
			}
		});
	});

	Describe("CanPlaceShape (pure)", [this]()
	{
		It("AcceptsAnInBoundsEmptyRegion", [this]()
		{
			TArray<bool> Occupied;
			Occupied.Init(false, 6 * 8);
			TestTrue(TEXT("2x1 fits at the origin of an empty grid"), ULensGridInventoryComponent::CanPlaceShape(0, 0, MakeRect(2, 1), 6, 8, Occupied));
		});

		It("RejectsRunningOffTheRightOrBottomEdge", [this]()
		{
			TArray<bool> Occupied;
			Occupied.Init(false, 6 * 8);
			TestFalse(TEXT("2 wide doesn't fit with only 1 column left"), ULensGridInventoryComponent::CanPlaceShape(5, 0, MakeRect(2, 1), 6, 8, Occupied));
			TestFalse(TEXT("2 tall doesn't fit with only 1 row left"), ULensGridInventoryComponent::CanPlaceShape(0, 7, MakeRect(1, 2), 6, 8, Occupied));
		});

		It("RejectsNegativeOrigin", [this]()
		{
			TArray<bool> Occupied;
			Occupied.Init(false, 6 * 8);
			TestFalse(TEXT("Negative X is out of bounds"), ULensGridInventoryComponent::CanPlaceShape(-1, 0, MakeRect(1, 1), 6, 8, Occupied));
		});

		It("RejectsOverlapWithAnOccupiedCell", [this]()
		{
			TArray<bool> Occupied;
			Occupied.Init(false, 6 * 8);
			Occupied[1 * 6 + 1] = true; // (X=1, Y=1)
			TestFalse(TEXT("A 2x2 footprint at (0,0) covers the occupied (1,1) cell"), ULensGridInventoryComponent::CanPlaceShape(0, 0, MakeRect(2, 2), 6, 8, Occupied));
			TestTrue(TEXT("A 1x1 at (0,0) alone doesn't touch (1,1)"), ULensGridInventoryComponent::CanPlaceShape(0, 0, MakeRect(1, 1), 6, 8, Occupied));
		});

		It("OnlyChecksTheShapesActualCellsNotItsBoundingBox", [this]()
		{
			// TelephotoHood's bounding box is 2x3, but (1,1) and (1,2) aren't part of the shape -
			// something else occupying just those cells shouldn't block it.
			const TArray<FIntPoint> Hood = { FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(0, 2) };
			TArray<bool> Occupied;
			Occupied.Init(false, 6 * 8);
			Occupied[1 * 6 + 1] = true; // (1,1) - inside the bounding box, outside the shape
			Occupied[2 * 6 + 1] = true; // (1,2) - inside the bounding box, outside the shape
			TestTrue(TEXT("Fits despite both bounding-box-only cells being occupied"), ULensGridInventoryComponent::CanPlaceShape(0, 0, Hood, 6, 8, Occupied));
		});
	});

	Describe("FindFirstFreeSlotForShape (pure)", [this]()
	{
		It("FindsTheOriginOnAnEmptyGrid", [this]()
		{
			TArray<bool> Occupied;
			Occupied.Init(false, 6 * 8);
			int32 X, Y, Rotation;
			TestTrue(TEXT("Finds a slot"), ULensGridInventoryComponent::FindFirstFreeSlotForShape(MakeRect(1, 1), 6, 8, Occupied, X, Y, Rotation));
			TestEqual(TEXT("At the origin"), X, 0);
			TestEqual(TEXT("At the origin"), Y, 0);
			TestEqual(TEXT("Unrotated"), Rotation, 0);
		});

		It("SkipsOccupiedCellsRowMajor", [this]()
		{
			TArray<bool> Occupied;
			Occupied.Init(false, 6 * 8);
			Occupied[0] = true; // (0,0)
			int32 X, Y, Rotation;
			TestTrue(TEXT("Still finds a slot"), ULensGridInventoryComponent::FindFirstFreeSlotForShape(MakeRect(1, 1), 6, 8, Occupied, X, Y, Rotation));
			TestEqual(TEXT("Next cell along the row"), X, 1);
			TestEqual(TEXT("Same row"), Y, 0);
		});

		It("ReturnsFalseWhenNothingFitsInAnyRotation", [this]()
		{
			TArray<bool> Occupied;
			Occupied.Init(true, 2 * 2); // every cell of a 2x2 grid occupied
			int32 X, Y, Rotation;
			TestFalse(TEXT("No room anywhere"), ULensGridInventoryComponent::FindFirstFreeSlotForShape(MakeRect(1, 1), 2, 2, Occupied, X, Y, Rotation));
		});

		It("FindsARotationThatFitsWhenTheUnrotatedShapeDoesnt", [this]()
		{
			// A 1x3 bar doesn't fit in a 2-tall grid upright, but does lying down (3x1) after one
			// 90 degree rotation.
			TArray<bool> Occupied;
			Occupied.Init(false, 3 * 2);
			int32 X, Y, Rotation;
			TestTrue(TEXT("Fits once rotated"), ULensGridInventoryComponent::FindFirstFreeSlotForShape(MakeRect(1, 3), 3, 2, Occupied, X, Y, Rotation));
			TestTrue(TEXT("Needed a rotation"), Rotation != 0);
		});
	});

	Describe("ULensGridInventoryComponent", [this]()
	{
		It("AddLensPlacesItAndReturnsAValidId", [this]()
		{
			const FGuid Id = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			TestTrue(TEXT("New lens gets a valid Id"), Id.IsValid());

			int32 X, Y;
			TestTrue(TEXT("It's placed in the grid"), Inventory->GetGridPosition(Id, X, Y));
			TestEqual(TEXT("At the origin, the grid is empty"), X, 0);
			TestEqual(TEXT("At the origin, the grid is empty"), Y, 0);
			TestEqual(TEXT("Unrotated by default"), Inventory->GetGridRotation(Id), 0);
		});

		It("SecondLensDoesNotOverlapTheFirst", [this]()
		{
			const FGuid FirstId = Inventory->AddLens(MakeLens(MakeRect(2, 2)));
			const FGuid SecondId = Inventory->AddLens(MakeLens(MakeRect(1, 1)));

			int32 FirstX, FirstY, SecondX, SecondY;
			Inventory->GetGridPosition(FirstId, FirstX, FirstY);
			Inventory->GetGridPosition(SecondId, SecondX, SecondY);

			const bool bOverlaps = SecondX >= FirstX && SecondX < FirstX + 2 && SecondY >= FirstY && SecondY < FirstY + 2;
			TestFalse(TEXT("Second lens was placed outside the first lens's 2x2 footprint"), bOverlaps);
		});

		It("RemoveLensFreesItsCellsForReuse", [this]()
		{
			const FGuid FirstId = Inventory->AddLens(MakeLens(MakeRect(ULensGridInventoryComponent::GridWidth, ULensGridInventoryComponent::GridHeight))); // fills the entire grid
			FLensDefinition Removed;
			TestTrue(TEXT("Removes successfully"), Inventory->RemoveLens(FirstId, Removed));

			const FGuid SecondId = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			TestTrue(TEXT("A new lens can be placed now the grid is empty again"), SecondId.IsValid());
		});

		It("RemoveLensOnUnknownIdFails", [this]()
		{
			FLensDefinition Removed;
			TestFalse(TEXT("Unknown Id returns false"), Inventory->RemoveLens(FGuid::NewGuid(), Removed));
		});

		It("MoveLensToGridRelocatesIt", [this]()
		{
			const FGuid Id = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			TestTrue(TEXT("Moves to a free cell"), Inventory->MoveLensToGrid(Id, 3, 3, 0));

			int32 X, Y;
			Inventory->GetGridPosition(Id, X, Y);
			TestEqual(TEXT("New X"), X, 3);
			TestEqual(TEXT("New Y"), Y, 3);
		});

		It("MoveLensToGridAtARotationStoresThatRotation", [this]()
		{
			const FGuid Id = Inventory->AddLens(MakeLens(MakeRect(1, 3)));
			TestTrue(TEXT("Moves and rotates"), Inventory->MoveLensToGrid(Id, 0, 0, 1));
			TestEqual(TEXT("Rotation stored"), Inventory->GetGridRotation(Id), 1);
		});

		It("MoveLensToGridFailsIntoAnOccupiedCellAndLeavesItWhereItWas", [this]()
		{
			const FGuid FirstId = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			Inventory->MoveLensToGrid(FirstId, 3, 3, 0);
			const FGuid SecondId = Inventory->AddLens(MakeLens(MakeRect(1, 1)));

			TestFalse(TEXT("Can't move onto an occupied cell"), Inventory->MoveLensToGrid(SecondId, 3, 3, 0));

			int32 X, Y;
			Inventory->GetGridPosition(SecondId, X, Y);
			const bool bStillAtOriginalSpot = !(X == 3 && Y == 3);
			TestTrue(TEXT("Failed move left the lens where it was"), bStillAtOriginalSpot);
		});

		It("MoveLensToHotbarEquipsItAndClearsItsGridCell", [this]()
		{
			const FGuid Id = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			TestTrue(TEXT("Moves into slot 0"), Inventory->MoveLensToHotbar(Id, 0));

			TestEqual(TEXT("Slot 0 now holds it"), Inventory->GetHotbarSlot(0), Id);

			int32 X, Y;
			TestFalse(TEXT("No longer has a grid position"), Inventory->GetGridPosition(Id, X, Y));
		});

		It("MoveLensToHotbarSwapsWithWhateverWasThere", [this]()
		{
			const FGuid GridLensId = Inventory->AddLens(MakeLens(MakeRect(1, 1), TEXT("Incoming")));
			const FGuid HotbarLensId = Inventory->AddLens(MakeLens(MakeRect(1, 1), TEXT("Displaced")));
			Inventory->MoveLensToHotbar(HotbarLensId, 0);

			TestTrue(TEXT("Moving the grid lens into the occupied slot succeeds"), Inventory->MoveLensToHotbar(GridLensId, 0));

			TestEqual(TEXT("Slot 0 now holds the incoming lens"), Inventory->GetHotbarSlot(0), GridLensId);

			int32 X, Y;
			TestTrue(TEXT("The displaced lens landed back in the grid somewhere"), Inventory->GetGridPosition(HotbarLensId, X, Y));
		});

		It("MovingTheSameLensToItsOwnHotbarSlotIsANoOpSuccess", [this]()
		{
			const FGuid Id = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			Inventory->MoveLensToHotbar(Id, 1);
			TestTrue(TEXT("Re-targeting the same slot succeeds without disturbing anything"), Inventory->MoveLensToHotbar(Id, 1));
			TestEqual(TEXT("Still in slot 1"), Inventory->GetHotbarSlot(1), Id);
		});

		It("SetActiveHotbarSlotBroadcastsTheNewSlotsOccupant", [this]()
		{
			const FGuid SlotZeroLens = Inventory->AddLens(MakeLens(MakeRect(1, 1), TEXT("Slot0")));
			const FGuid SlotOneLens = Inventory->AddLens(MakeLens(MakeRect(1, 1), TEXT("Slot1")));
			Inventory->MoveLensToHotbar(SlotZeroLens, 0);
			Inventory->MoveLensToHotbar(SlotOneLens, 1);

			FGuid BroadcastLensId;
			int32 BroadcastCount = 0;
			Inventory->OnActiveLensChanged.AddLambda([&BroadcastLensId, &BroadcastCount](FGuid LensId)
			{
				BroadcastLensId = LensId;
				++BroadcastCount;
			});

			Inventory->SetActiveHotbarSlot(1);

			TestEqual(TEXT("Broadcasts once"), BroadcastCount, 1);
			TestEqual(TEXT("With slot 1's lens"), BroadcastLensId, SlotOneLens);
		});

		It("AddLensReturnsInvalidGuidWhenTheGridIsFull", [this]()
		{
			Inventory->AddLens(MakeLens(MakeRect(ULensGridInventoryComponent::GridWidth, ULensGridInventoryComponent::GridHeight)));
			const FGuid Overflow = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			TestFalse(TEXT("No room left anywhere"), Overflow.IsValid());
		});

		It("AddLensAutoRotatesWhenOnlyARotatedOrientationFits", [this]()
		{
			// Leave a single 1-wide, 3-tall gap down the right edge of the grid, then try to add a
			// lens shaped 3 wide x 1 tall - it only fits there rotated upright.
			Inventory->AddLens(MakeLens(MakeRect(ULensGridInventoryComponent::GridWidth - 1, ULensGridInventoryComponent::GridHeight)));
			const FGuid Id = Inventory->AddLens(MakeLens(MakeRect(3, 1)));
			TestTrue(TEXT("Fits once auto-rotated"), Id.IsValid());
			TestTrue(TEXT("Rotation was applied"), Inventory->GetGridRotation(Id) != 0);
		});

		It("CanPlaceShapeAtExcludesTheLensOwnCurrentCells", [this]()
		{
			const FGuid Id = Inventory->AddLens(MakeLens(MakeRect(2, 2)));
			int32 X, Y;
			Inventory->GetGridPosition(Id, X, Y);
			TestTrue(TEXT("A lens can be checked against its own current spot"), Inventory->CanPlaceShapeAt(Id, X, Y, 0));
		});

		It("CanPlaceShapeAtRejectsAnotherLensCells", [this]()
		{
			const FGuid FirstId = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			const FGuid SecondId = Inventory->AddLens(MakeLens(MakeRect(1, 1)));
			int32 FirstX, FirstY;
			Inventory->GetGridPosition(FirstId, FirstX, FirstY);
			TestFalse(TEXT("Second lens can't preview-place onto the first's cell"), Inventory->CanPlaceShapeAt(SecondId, FirstX, FirstY, 0));
		});
	});
}

#endif // WITH_DEV_AUTOMATION_TESTS
