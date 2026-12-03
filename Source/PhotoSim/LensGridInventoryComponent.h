#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LensDefinition.h"
#include "LensGridInventoryComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnLensInventoryChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnActiveLensChanged, FGuid );

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PHOTOSIM_API ULensGridInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 GridWidth = 6;
	static constexpr int32 GridHeight = 8;
	static constexpr int32 NumHotbarSlots = 3;

	FGuid AddLens(const FLensDefinition& Definition);

	bool RemoveLens(const FGuid& LensId, FLensDefinition& OutDefinition);

	bool CanPlaceShapeAt(const FGuid& LensId, int32 X, int32 Y, int32 Rotation) const;

	bool MoveLensToGrid(const FGuid& LensId, int32 X, int32 Y, int32 Rotation);

	int32 GetGridRotation(const FGuid& LensId) const;

	bool MoveLensToHotbar(const FGuid& LensId, int32 HotbarSlotIndex);

	FGuid GetHotbarSlot(int32 HotbarSlotIndex) const;

	bool GetGridPosition(const FGuid& LensId, int32& OutX, int32& OutY) const;

	const FLensDefinition* FindDefinition(const FGuid& LensId) const;

	void GetAllLensIds(TArray<FGuid>& OutIds) const;

	UFUNCTION(BlueprintCallable, Category = "Lens Inventory")
	void SetActiveHotbarSlot(int32 SlotIndex);

	int32 GetActiveHotbarSlotIndex() const { return ActiveHotbarSlotIndex; }

	FOnLensInventoryChanged OnInventoryChanged;

	FOnActiveLensChanged OnActiveLensChanged;

	static TArray<FIntPoint> RotateShape(const TArray<FIntPoint>& Cells, int32 Steps);

	static bool CanPlaceShape(int32 X, int32 Y, const TArray<FIntPoint>& ShapeCells, int32 InGridWidth, int32 InGridHeight, const TArray<bool>& OccupiedCells);

	static bool FindFirstFreeSlotForShape(const TArray<FIntPoint>& ShapeCells, int32 InGridWidth, int32 InGridHeight, const TArray<bool>& OccupiedCells, int32& OutX, int32& OutY, int32& OutRotation);

protected:
	virtual void BeginPlay() override;

private:

	void RefreshCarriedWeight();

	TMap<FGuid, FLensDefinition> OwnedLenses;
	TMap<FGuid, FIntPoint> GridPositions;

	TMap<FGuid, int32> GridRotations;
	TArray<FGuid> HotbarSlots{FGuid(), FGuid(), FGuid()};
	int32 ActiveHotbarSlotIndex = 0;

	TArray<bool> BuildOccupancyGrid(const FGuid& ExcludeId) const;

	void ClearPlacement(const FGuid& LensId);

	bool PlaceInFirstFreeGridSlot(const FGuid& LensId);

	void BroadcastActiveLensIfSlotAffected(int32 AffectedSlotIndex);
};
