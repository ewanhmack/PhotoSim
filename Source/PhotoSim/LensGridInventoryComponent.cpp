// Copyright Epic Games, Inc. All Rights Reserved.

#include "LensGridInventoryComponent.h"
#include "InventoryComponent.h"

void ULensGridInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	OnInventoryChanged.AddUObject(this, &ULensGridInventoryComponent::RefreshCarriedWeight);
	RefreshCarriedWeight();
}

void ULensGridInventoryComponent::RefreshCarriedWeight()
{
	AActor* Owner = GetOwner();
	UInventoryComponent* Inventory = Owner != nullptr ? Owner->FindComponentByClass<UInventoryComponent>() : nullptr;
	if (Inventory == nullptr)
	{
		return;
	}

	float TotalWeightKG = 0.f;
	for (const TPair<FGuid, FLensDefinition>& Entry : OwnedLenses)
	{
		TotalWeightKG += Entry.Value.WeightKG;
	}

	Inventory->RegisterWeight(this, TotalWeightKG);
}

TArray<FIntPoint> ULensGridInventoryComponent::RotateShape(const TArray<FIntPoint>& Cells, int32 Steps)
{
	TArray<FIntPoint> Result = Cells;
	Steps = ((Steps % 4) + 4) % 4;

	for (int32 Step = 0; Step < Steps; ++Step)
	{
		int32 MaxY = 0;
		for (const FIntPoint& Cell : Result)
		{
			MaxY = FMath::Max(MaxY, Cell.Y);
		}

		// Clockwise 90: (x,y) -> (MaxY - y, x). With the input already normalized to min (0,0),
		// this lands the result normalized too - no separate re-offset pass needed.
		for (FIntPoint& Cell : Result)
		{
			Cell = FIntPoint(MaxY - Cell.Y, Cell.X);
		}
	}

	return Result;
}

bool ULensGridInventoryComponent::CanPlaceShape(int32 X, int32 Y, const TArray<FIntPoint>& ShapeCells, int32 InGridWidth, int32 InGridHeight, const TArray<bool>& OccupiedCells)
{
	for (const FIntPoint& Cell : ShapeCells)
	{
		const int32 CellX = X + Cell.X;
		const int32 CellY = Y + Cell.Y;
		if (CellX < 0 || CellY < 0 || CellX >= InGridWidth || CellY >= InGridHeight)
		{
			return false;
		}
		if (OccupiedCells[CellY * InGridWidth + CellX])
		{
			return false;
		}
	}

	return true;
}

bool ULensGridInventoryComponent::FindFirstFreeSlotForShape(const TArray<FIntPoint>& ShapeCells, int32 InGridWidth, int32 InGridHeight, const TArray<bool>& OccupiedCells, int32& OutX, int32& OutY, int32& OutRotation)
{
	for (int32 Rotation = 0; Rotation < 4; ++Rotation)
	{
		const TArray<FIntPoint> Rotated = RotateShape(ShapeCells, Rotation);
		for (int32 Y = 0; Y < InGridHeight; ++Y)
		{
			for (int32 X = 0; X < InGridWidth; ++X)
			{
				if (CanPlaceShape(X, Y, Rotated, InGridWidth, InGridHeight, OccupiedCells))
				{
					OutX = X;
					OutY = Y;
					OutRotation = Rotation;
					return true;
				}
			}
		}
	}

	return false;
}

TArray<bool> ULensGridInventoryComponent::BuildOccupancyGrid(const FGuid& ExcludeId) const
{
	TArray<bool> Occupied;
	Occupied.Init(false, GridWidth * GridHeight);

	for (const TPair<FGuid, FIntPoint>& Entry : GridPositions)
	{
		if (Entry.Key == ExcludeId)
		{
			continue;
		}

		const FLensDefinition* Definition = OwnedLenses.Find(Entry.Key);
		if (Definition == nullptr)
		{
			continue;
		}

		const TArray<FIntPoint> RotatedCells = RotateShape(Definition->ShapeCells, GridRotations.FindRef(Entry.Key));
		for (const FIntPoint& Cell : RotatedCells)
		{
			const int32 CellX = Entry.Value.X + Cell.X;
			const int32 CellY = Entry.Value.Y + Cell.Y;
			if (CellX >= 0 && CellX < GridWidth && CellY >= 0 && CellY < GridHeight)
			{
				Occupied[CellY * GridWidth + CellX] = true;
			}
		}
	}

	return Occupied;
}

FGuid ULensGridInventoryComponent::AddLens(const FLensDefinition& Definition)
{
	TArray<bool> Occupied = BuildOccupancyGrid(FGuid());

	int32 X, Y, Rotation;
	if (!FindFirstFreeSlotForShape(Definition.ShapeCells, GridWidth, GridHeight, Occupied, X, Y, Rotation))
	{
		return FGuid();
	}

	const FGuid NewId = FGuid::NewGuid();
	OwnedLenses.Add(NewId, Definition);
	GridPositions.Add(NewId, FIntPoint(X, Y));
	GridRotations.Add(NewId, Rotation);

	OnInventoryChanged.Broadcast();
	return NewId;
}

bool ULensGridInventoryComponent::RemoveLens(const FGuid& LensId, FLensDefinition& OutDefinition)
{
	const FLensDefinition* Definition = OwnedLenses.Find(LensId);
	if (Definition == nullptr)
	{
		return false;
	}

	OutDefinition = *Definition;
	ClearPlacement(LensId);
	OwnedLenses.Remove(LensId);

	OnInventoryChanged.Broadcast();
	return true;
}

bool ULensGridInventoryComponent::CanPlaceShapeAt(const FGuid& LensId, int32 X, int32 Y, int32 Rotation) const
{
	const FLensDefinition* Definition = OwnedLenses.Find(LensId);
	if (Definition == nullptr)
	{
		return false;
	}
	return CanPlaceShape(X, Y, RotateShape(Definition->ShapeCells, Rotation), GridWidth, GridHeight, BuildOccupancyGrid(LensId));
}

bool ULensGridInventoryComponent::MoveLensToGrid(const FGuid& LensId, int32 X, int32 Y, int32 Rotation)
{
	Rotation = ((Rotation % 4) + 4) % 4;
	if (!OwnedLenses.Contains(LensId) || !CanPlaceShapeAt(LensId, X, Y, Rotation))
	{
		return false;
	}

	const int32 PreviousHotbarSlot = HotbarSlots.IndexOfByKey(LensId);

	ClearPlacement(LensId);
	GridPositions.Add(LensId, FIntPoint(X, Y));
	GridRotations.Add(LensId, Rotation);

	if (PreviousHotbarSlot != INDEX_NONE)
	{
		BroadcastActiveLensIfSlotAffected(PreviousHotbarSlot);
	}

	OnInventoryChanged.Broadcast();
	return true;
}

int32 ULensGridInventoryComponent::GetGridRotation(const FGuid& LensId) const
{
	return GridRotations.FindRef(LensId);
}

bool ULensGridInventoryComponent::MoveLensToHotbar(const FGuid& LensId, int32 HotbarSlotIndex)
{
	if (!OwnedLenses.Contains(LensId) || !HotbarSlots.IsValidIndex(HotbarSlotIndex))
	{
		return false;
	}

	if (HotbarSlots[HotbarSlotIndex] == LensId)
	{
		return true;
	}

	const FGuid DisplacedLensId = HotbarSlots[HotbarSlotIndex];
	FIntPoint MoverOldGridPosition(0, 0);
	const bool bMoverWasInGrid = GridPositions.RemoveAndCopyValue(LensId, MoverOldGridPosition);
	const int32 MoverOldHotbarSlot = HotbarSlots.IndexOfByKey(LensId);
	if (MoverOldHotbarSlot != INDEX_NONE)
	{
		HotbarSlots[MoverOldHotbarSlot] = FGuid();
	}

	if (DisplacedLensId.IsValid())
	{
		// Try to put the displaced lens back exactly where the mover came from, at whatever
		// rotation it already had, if the mover came from the grid and the displaced lens's shape
		// fits there too; otherwise the first free slot (any rotation); if neither works the
		// displaced lens is left with no placement (still owned).
		const int32 DisplacedRotation = GridRotations.FindRef(DisplacedLensId);
		bool bPlaced = false;
		if (bMoverWasInGrid && CanPlaceShapeAt(DisplacedLensId, MoverOldGridPosition.X, MoverOldGridPosition.Y, DisplacedRotation))
		{
			GridPositions.Add(DisplacedLensId, MoverOldGridPosition);
			GridRotations.Add(DisplacedLensId, DisplacedRotation);
			bPlaced = true;
		}
		if (!bPlaced)
		{
			PlaceInFirstFreeGridSlot(DisplacedLensId);
		}
	}

	HotbarSlots[HotbarSlotIndex] = LensId;

	BroadcastActiveLensIfSlotAffected(HotbarSlotIndex);
	if (MoverOldHotbarSlot != INDEX_NONE)
	{
		BroadcastActiveLensIfSlotAffected(MoverOldHotbarSlot);
	}

	OnInventoryChanged.Broadcast();
	return true;
}

FGuid ULensGridInventoryComponent::GetHotbarSlot(int32 HotbarSlotIndex) const
{
	return HotbarSlots.IsValidIndex(HotbarSlotIndex) ? HotbarSlots[HotbarSlotIndex] : FGuid();
}

bool ULensGridInventoryComponent::GetGridPosition(const FGuid& LensId, int32& OutX, int32& OutY) const
{
	if (const FIntPoint* Position = GridPositions.Find(LensId))
	{
		OutX = Position->X;
		OutY = Position->Y;
		return true;
	}
	return false;
}

const FLensDefinition* ULensGridInventoryComponent::FindDefinition(const FGuid& LensId) const
{
	return OwnedLenses.Find(LensId);
}

void ULensGridInventoryComponent::GetAllLensIds(TArray<FGuid>& OutIds) const
{
	OwnedLenses.GenerateKeyArray(OutIds);
}

void ULensGridInventoryComponent::SetActiveHotbarSlot(int32 SlotIndex)
{
	if (!HotbarSlots.IsValidIndex(SlotIndex) || SlotIndex == ActiveHotbarSlotIndex)
	{
		return;
	}

	ActiveHotbarSlotIndex = SlotIndex;
	OnActiveLensChanged.Broadcast(HotbarSlots[SlotIndex]);
}

void ULensGridInventoryComponent::ClearPlacement(const FGuid& LensId)
{
	GridPositions.Remove(LensId);
	GridRotations.Remove(LensId);
	const int32 HotbarSlotIndex = HotbarSlots.IndexOfByKey(LensId);
	if (HotbarSlotIndex != INDEX_NONE)
	{
		HotbarSlots[HotbarSlotIndex] = FGuid();
		BroadcastActiveLensIfSlotAffected(HotbarSlotIndex);
	}
}

bool ULensGridInventoryComponent::PlaceInFirstFreeGridSlot(const FGuid& LensId)
{
	const FLensDefinition* Definition = OwnedLenses.Find(LensId);
	if (Definition == nullptr)
	{
		return false;
	}

	int32 X, Y, Rotation;
	if (!FindFirstFreeSlotForShape(Definition->ShapeCells, GridWidth, GridHeight, BuildOccupancyGrid(LensId), X, Y, Rotation))
	{
		return false;
	}

	GridPositions.Add(LensId, FIntPoint(X, Y));
	GridRotations.Add(LensId, Rotation);
	return true;
}

void ULensGridInventoryComponent::BroadcastActiveLensIfSlotAffected(int32 AffectedSlotIndex)
{
	if (AffectedSlotIndex == ActiveHotbarSlotIndex)
	{
		OnActiveLensChanged.Broadcast(HotbarSlots[ActiveHotbarSlotIndex]);
	}
}
