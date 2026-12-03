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

	static constexpr int32 MaxPreviewDim = 4;

	TSharedRef<SWidget> MakeCurrentCameraCard();
	TSharedRef<SWidget> MakeGrid();
	TSharedRef<SWidget> MakeHotbar();
	TSharedRef<SWidget> MakeGridCell(int32 X, int32 Y);
	TSharedRef<SWidget> MakeHotbarSlot(int32 SlotIndex, float SlotSize);
	TSharedRef<SWidget> MakeDraggedPreview();

	FReply HandleCellClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent, int32 X, int32 Y);

	FReply HandleHotbarSlotClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent, int32 SlotIndex);

	FReply HandleScrimClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent);

	FGuid GetLensAt(int32 X, int32 Y) const;

	bool IsAnchorCell(int32 X, int32 Y, FGuid& OutLensId) const;

	bool TryGetHoveredGridCell(int32& OutX, int32& OutY) const;

	bool IsPlacementPreviewCell(int32 X, int32 Y, int32 HoverX, int32 HoverY) const;

	FSlateColor GetCellColor(int32 X, int32 Y) const;

	EVisibility GetCellEdgeVisibility(int32 X, int32 Y, int32 EdgeDirection) const;
	FText GetCellLabel(int32 X, int32 Y) const;

	FText GetCellTooltip(int32 X, int32 Y) const;

	FSlateColor GetHotbarSlotColor(int32 SlotIndex) const;
	FText GetHotbarSlotLabel(int32 SlotIndex) const;

	UTP_CameraComponent* GetEquippedCamera() const;
	FText GetCurrentCameraText() const;

	FText MakeShortLabel(const FLensDefinition& Lens) const;

	FText MakeGridCellLabel(const FLensDefinition& Lens) const;

	EVisibility GetDraggedPreviewVisibility() const;

	EVisibility GetPreviewCellVisibility(int32 X, int32 Y) const;
	FText GetPreviewCellLabel(int32 X, int32 Y) const;
	FMargin GetDraggedPreviewOffset() const;

	void TryPickUp(const FGuid& LensId);

	void DropCarriedLensIntoWorld();

	TWeakObjectPtr<APhotoSimCharacter> OwningCharacter;
	TWeakObjectPtr<ULensGridInventoryComponent> LensInventory;

	FGuid CarriedLensId;

	int32 CarriedLensRotation = 0;

	FVector2D CursorPosition = FVector2D::ZeroVector;

	TArray<TSharedPtr<SBorder>> GridCellBorders;
};
