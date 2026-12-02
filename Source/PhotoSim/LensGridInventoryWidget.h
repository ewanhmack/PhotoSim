// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateStructs.h"
#include "LensGridInventoryWidget.generated.h"

class ULensGridInventoryComponent;
class UTP_CameraComponent;
class APhotoSimCharacter;
class SBorder;
struct FLensDefinition;

/**
 * Lens backpack: a Current Camera card, a Current Lens / hotbar strip, and the packed-backpack
 * grid, built entirely in C++ via Slate (same house style as the other HUD widgets). Click to pick
 * up / click to place, same as before - click a lens to carry it (it follows the cursor via a
 * floating preview), click a cell or hotbar slot to place it there, click outside the panel to drop
 * it in the world. Right-click while carrying rotates it 90 degrees.
 *
 * A lens's grid footprint isn't always a filled rectangle (FLensDefinition::ShapeCells) - a big
 * telephoto's silhouette can be bigger than its bounding box, Tetris-piece style - so both the grid
 * cells and the floating preview are driven by the actual rotated cell list, not a uniform tinted
 * rectangle. While carrying and hovering the grid, the cells the shape would occupy highlight green
 * (fits) or red (blocked) - without this, placing an irregular shape is just guessing blind.
 *
 * Each grid cell and hotbar slot is its own SBorder with a bound OnMouseButtonDown that identifies
 * exactly which cell was pressed via a captured payload (X, Y or slot index) - see
 * HandleCellClicked - rather than reconstructing cell coordinates from raw pixel math. The hovered
 * grid cell (for the placement preview) is found the same Slate-native way, by asking each cell's
 * own SBorder whether the cursor is over it (IsHovered()), which is why the cell borders are kept
 * in GridCellBorders rather than only existing inside the widget tree.
 */
UCLASS()
class PHOTOSIM_API ULensGridInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetOwningCharacter(APhotoSimCharacter* InCharacter);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	static constexpr float CellSize = 40.f;
	static constexpr float HotbarSlotPadding = 6.f;
	static constexpr float CurrentLensSlotSize = 76.f;
	static constexpr float FavoriteSlotSize = 50.f;
	/** Bounding box (both dimensions) big enough to hold any catalog shape template, at any rotation - see ULensJSONImporter::ELensShapeTemplate. The floating preview is always built at this fixed size so it never needs to rebuild its widget tree when the carried lens or its rotation changes. */
	static constexpr int32 MaxPreviewDim = 4;

	TSharedRef<SWidget> MakeCurrentCameraCard();
	TSharedRef<SWidget> MakeGrid();
	TSharedRef<SWidget> MakeHotbar();
	TSharedRef<SWidget> MakeGridCell(int32 X, int32 Y);
	TSharedRef<SWidget> MakeHotbarSlot(int32 SlotIndex, float SlotSize);
	TSharedRef<SWidget> MakeDraggedPreview();

	/** Picks up the lens at (X,Y) if nothing's carried yet; places whatever's carried there (at CarriedLensRotation) if something is. */
	FReply HandleCellClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent, int32 X, int32 Y);
	/** Picks up the lens in HotbarSlotIndex if nothing's carried yet; places whatever's carried into that slot if something is. */
	FReply HandleHotbarSlotClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent, int32 SlotIndex);
	/** Drops whatever's carried into the world. Bound to the scrim behind the panel, so clicking outside the panel while carrying something is "drop it". */
	FReply HandleScrimClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent);

	/** The lens anchored at (or covering, at its current rotation) (X,Y) - excludes whatever's currently carried, since that's visually "picked up" off the grid. Invalid Guid if empty. */
	FGuid GetLensAt(int32 X, int32 Y) const;
	/** True (and sets OutLensId) only if (X,Y) is specifically a lens's anchor cell, not just any cell its rotated shape covers - used to only draw the label once per lens. */
	bool IsAnchorCell(int32 X, int32 Y, FGuid& OutLensId) const;
	/** The first grid cell whose own SBorder reports IsHovered(), if any - the placement-preview anchor while carrying. */
	bool TryGetHoveredGridCell(int32& OutX, int32& OutY) const;
	/** True if (X,Y) is one of CarriedLensId's shape cells (rotated by CarriedLensRotation) anchored at (HoverX,HoverY). */
	bool IsPlacementPreviewCell(int32 X, int32 Y, int32 HoverX, int32 HoverY) const;

	FSlateColor GetCellColor(int32 X, int32 Y) const;
	/** Visible only on the outer perimeter of a lens's shape - EdgeDirection is 0=Top, 1=Bottom, 2=Left, 3=Right. Compares against the neighbour cell on that side: no outline between two cells of the same lens, one on every side that borders empty space, the grid edge, or a different lens. */
	EVisibility GetCellEdgeVisibility(int32 X, int32 Y, int32 EdgeDirection) const;
	FText GetCellLabel(int32 X, int32 Y) const;
	/** Full lens name, for a tooltip - the on-cell label itself is too compact to be legible as more than a number */
	FText GetCellTooltip(int32 X, int32 Y) const;

	FSlateColor GetHotbarSlotColor(int32 SlotIndex) const;
	FText GetHotbarSlotLabel(int32 SlotIndex) const;

	UTP_CameraComponent* GetEquippedCamera() const;
	FText GetCurrentCameraText() const;

	FText MakeShortLabel(const FLensDefinition& Lens) const;
	/** Even more compact than MakeShortLabel, for the tiny grid cells specifically - see its own comment */
	FText MakeGridCellLabel(const FLensDefinition& Lens) const;

	EVisibility GetDraggedPreviewVisibility() const;
	/** Visible only for the carried shape's (rotated) cells; (0,0) alone also carries the label. */
	EVisibility GetPreviewCellVisibility(int32 X, int32 Y) const;
	FText GetPreviewCellLabel(int32 X, int32 Y) const;
	FMargin GetDraggedPreviewOffset() const;

	/** Carries LensId (toggling it off the grid/hotbar visually) if nothing's carried yet. No-op if something's already carried. Resets CarriedLensRotation to 0. */
	void TryPickUp(const FGuid& LensId);
	/** Removes CarriedLensId from the inventory and spawns an ALensPickup at the owning character's feet, then clears the carry. */
	void DropCarriedLensIntoWorld();

	TWeakObjectPtr<APhotoSimCharacter> OwningCharacter;
	TWeakObjectPtr<ULensGridInventoryComponent> LensInventory;

	FGuid CarriedLensId;
	/** 0-3 clockwise 90 degree steps, applied to the carried lens's canonical shape. Reset to 0 on every new pickup; changed only by right-clicking while carrying. */
	int32 CarriedLensRotation = 0;
	/** Local-space position within this widget's own root geometry, updated every NativeOnMouseMove */
	FVector2D CursorPosition = FVector2D::ZeroVector;

	/** Indexed [Y * GridWidth + X] - see TryGetHoveredGridCell. Populated once in MakeGrid. */
	TArray<TSharedPtr<SBorder>> GridCellBorders;
};
