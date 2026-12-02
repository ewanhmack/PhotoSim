// Copyright Epic Games, Inc. All Rights Reserved.

#include "LensGridInventoryWidget.h"
#include "LensGridInventoryComponent.h"
#include "LensPickup.h"
#include "PhotoSimCharacter.h"
#include "TP_CameraComponent.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Engine/World.h"

void ULensGridInventoryWidget::SetOwningCharacter(APhotoSimCharacter* InCharacter)
{
	OwningCharacter = InCharacter;
	LensInventory = InCharacter != nullptr ? InCharacter->GetLensInventoryComponent() : nullptr;
}

FGuid ULensGridInventoryWidget::GetLensAt(int32 X, int32 Y) const
{
	if (!LensInventory.IsValid())
	{
		return FGuid();
	}

	TArray<FGuid> Ids;
	LensInventory->GetAllLensIds(Ids);
	for (const FGuid& Id : Ids)
	{
		if (CarriedLensId.IsValid() && Id == CarriedLensId)
		{
			continue; // visually picked up - doesn't occupy its old cell while carried
		}

		int32 LensX, LensY;
		const FLensDefinition* Definition = LensInventory->FindDefinition(Id);
		if (Definition == nullptr || !LensInventory->GetGridPosition(Id, LensX, LensY))
		{
			continue;
		}

		const int32 Rotation = LensInventory->GetGridRotation(Id);
		for (const FIntPoint& Cell : ULensGridInventoryComponent::RotateShape(Definition->ShapeCells, Rotation))
		{
			if (LensX + Cell.X == X && LensY + Cell.Y == Y)
			{
				return Id;
			}
		}
	}

	return FGuid();
}

bool ULensGridInventoryWidget::IsAnchorCell(int32 X, int32 Y, FGuid& OutLensId) const
{
	const FGuid LensId = GetLensAt(X, Y);
	int32 LensX, LensY;
	if (!LensId.IsValid() || !LensInventory.IsValid() || !LensInventory->GetGridPosition(LensId, LensX, LensY))
	{
		return false;
	}

	if (LensX == X && LensY == Y)
	{
		OutLensId = LensId;
		return true;
	}

	return false;
}

bool ULensGridInventoryWidget::TryGetHoveredGridCell(int32& OutX, int32& OutY) const
{
	for (int32 Index = 0; Index < GridCellBorders.Num(); ++Index)
	{
		if (GridCellBorders[Index].IsValid() && GridCellBorders[Index]->IsHovered())
		{
			OutX = Index % ULensGridInventoryComponent::GridWidth;
			OutY = Index / ULensGridInventoryComponent::GridWidth;
			return true;
		}
	}
	return false;
}

bool ULensGridInventoryWidget::IsPlacementPreviewCell(int32 X, int32 Y, int32 HoverX, int32 HoverY) const
{
	if (!LensInventory.IsValid())
	{
		return false;
	}
	const FLensDefinition* Definition = LensInventory->FindDefinition(CarriedLensId);
	if (Definition == nullptr)
	{
		return false;
	}

	for (const FIntPoint& Cell : ULensGridInventoryComponent::RotateShape(Definition->ShapeCells, CarriedLensRotation))
	{
		if (HoverX + Cell.X == X && HoverY + Cell.Y == Y)
		{
			return true;
		}
	}
	return false;
}

namespace
{
	/** A distinct, consistent colour per lens (hashed from its Guid) rather than one uniform brown
	 * for every lens - without this, two different lenses sitting edge to edge in the grid read as
	 * one undifferentiated blob of colour instead of two separate pieces. */
	FLinearColor ColorForLens(const FGuid& LensId)
	{
		const uint8 Hue = static_cast<uint8>(GetTypeHash(LensId) % 256);
		return FLinearColor::MakeFromHSV8(Hue, 130, 220);
	}
}

FSlateColor ULensGridInventoryWidget::GetCellColor(int32 X, int32 Y) const
{
	int32 HoverX, HoverY;
	if (CarriedLensId.IsValid() && TryGetHoveredGridCell(HoverX, HoverY) && IsPlacementPreviewCell(X, Y, HoverX, HoverY))
	{
		const bool bFits = LensInventory.IsValid() && LensInventory->CanPlaceShapeAt(CarriedLensId, HoverX, HoverY, CarriedLensRotation);
		return FSlateColor(bFits ? FLinearColor(0.3f, 0.8f, 0.35f, 0.6f) : FLinearColor(0.85f, 0.22f, 0.2f, 0.6f));
	}

	FGuid AnchorId;
	if (IsAnchorCell(X, Y, AnchorId))
	{
		FLinearColor Color = ColorForLens(AnchorId);
		Color.A = 0.85f;
		return FSlateColor(Color);
	}
	const FGuid BodyLensId = GetLensAt(X, Y);
	if (BodyLensId.IsValid())
	{
		FLinearColor Color = ColorForLens(BodyLensId);
		Color.A = 0.6f;
		return FSlateColor(Color);
	}
	return FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.05f));
}

EVisibility ULensGridInventoryWidget::GetCellEdgeVisibility(int32 X, int32 Y, int32 EdgeDirection) const
{
	const FGuid ThisLens = GetLensAt(X, Y);
	if (!ThisLens.IsValid())
	{
		return EVisibility::Collapsed;
	}

	int32 NeighborX = X;
	int32 NeighborY = Y;
	switch (EdgeDirection)
	{
	case 0: NeighborY -= 1; break; // Top
	case 1: NeighborY += 1; break; // Bottom
	case 2: NeighborX -= 1; break; // Left
	default: NeighborX += 1; break; // Right
	}

	return GetLensAt(NeighborX, NeighborY) != ThisLens ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

FText ULensGridInventoryWidget::GetCellLabel(int32 X, int32 Y) const
{
	FGuid AnchorId;
	if (!IsAnchorCell(X, Y, AnchorId) || !LensInventory.IsValid())
	{
		return FText::GetEmpty();
	}

	const FLensDefinition* Definition = LensInventory->FindDefinition(AnchorId);
	return Definition != nullptr ? MakeGridCellLabel(*Definition) : FText::GetEmpty();
}

FSlateColor ULensGridInventoryWidget::GetHotbarSlotColor(int32 SlotIndex) const
{
	if (!LensInventory.IsValid())
	{
		return FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.08f));
	}

	const FGuid LensId = LensInventory->GetHotbarSlot(SlotIndex);
	const bool bIsEmptyOrCarried = !LensId.IsValid() || (CarriedLensId.IsValid() && LensId == CarriedLensId);
	const bool bIsActive = LensInventory->GetActiveHotbarSlotIndex() == SlotIndex;

	if (!bIsEmptyOrCarried)
	{
		return FSlateColor(bIsActive ? FLinearColor(0.35f, 0.75f, 0.45f, 0.65f) : FLinearColor(0.45f, 0.32f, 0.16f, 0.6f));
	}
	return FSlateColor(bIsActive ? FLinearColor(0.35f, 0.75f, 0.45f, 0.25f) : FLinearColor(1.f, 1.f, 1.f, 0.08f));
}

FText ULensGridInventoryWidget::GetHotbarSlotLabel(int32 SlotIndex) const
{
	if (!LensInventory.IsValid())
	{
		return FText::GetEmpty();
	}

	const FGuid LensId = LensInventory->GetHotbarSlot(SlotIndex);
	const FLensDefinition* Definition = (CarriedLensId.IsValid() && LensId == CarriedLensId) ? nullptr : LensInventory->FindDefinition(LensId);
	return Definition != nullptr ? MakeShortLabel(*Definition) : FText::FromString(FString::Printf(TEXT("%d"), SlotIndex + 1));
}

UTP_CameraComponent* ULensGridInventoryWidget::GetEquippedCamera() const
{
	if (!OwningCharacter.IsValid())
	{
		return nullptr;
	}
	UTP_CameraComponent* Found = nullptr;
	OwningCharacter->GetInstanceComponents().FindItemByClass<UTP_CameraComponent>(&Found);
	return Found;
}

FText ULensGridInventoryWidget::GetCurrentCameraText() const
{
	UTP_CameraComponent* Camera = GetEquippedCamera();
	if (Camera == nullptr)
	{
		return FText::FromString(TEXT("No camera equipped"));
	}

	const FCameraBodyDefinition& Body = Camera->CurrentBodyDefinition;
	const TCHAR* MediumText = Body.MediumType == ECameraMediumType::Film ? TEXT("Film") : TEXT("Digital");
	return FText::FromString(FString::Printf(TEXT("%s\n%s - %.1fkg"), *Body.Name.ToString(), MediumText, Body.WeightKG));
}

FText ULensGridInventoryWidget::MakeShortLabel(const FLensDefinition& Lens) const
{
	if (Lens.IsPrime())
	{
		return FText::FromString(FString::Printf(TEXT("%dmm"), FMath::RoundToInt(Lens.MaxFocalLengthMM)));
	}
	return FText::FromString(FString::Printf(TEXT("%d-%d"), FMath::RoundToInt(Lens.MinFocalLengthMM), FMath::RoundToInt(Lens.MaxFocalLengthMM)));
}

FText ULensGridInventoryWidget::MakeGridCellLabel(const FLensDefinition& Lens) const
{
	// Grid cells are too small (CellSize px) for "mm"/dashes to fit legibly even at the smallest
	// readable font - just the number(s), full name is in the tooltip instead.
	if (Lens.IsPrime())
	{
		return FText::AsNumber(FMath::RoundToInt(Lens.MaxFocalLengthMM));
	}
	return FText::FromString(FString::Printf(TEXT("%d/%d"), FMath::RoundToInt(Lens.MinFocalLengthMM), FMath::RoundToInt(Lens.MaxFocalLengthMM)));
}

FText ULensGridInventoryWidget::GetCellTooltip(int32 X, int32 Y) const
{
	FGuid AnchorId;
	if (!IsAnchorCell(X, Y, AnchorId) || !LensInventory.IsValid())
	{
		return FText::GetEmpty();
	}
	const FLensDefinition* Definition = LensInventory->FindDefinition(AnchorId);
	return Definition != nullptr ? Definition->Name : FText::GetEmpty();
}

void ULensGridInventoryWidget::TryPickUp(const FGuid& LensId)
{
	if (!CarriedLensId.IsValid() && LensId.IsValid())
	{
		CarriedLensId = LensId;
		CarriedLensRotation = 0;
	}
}

void ULensGridInventoryWidget::DropCarriedLensIntoWorld()
{
	if (!LensInventory.IsValid() || !CarriedLensId.IsValid())
	{
		return;
	}

	FLensDefinition RemovedDefinition;
	const bool bRemoved = LensInventory->RemoveLens(CarriedLensId, RemovedDefinition);
	CarriedLensId = FGuid();
	CarriedLensRotation = 0;

	if (!bRemoved || !OwningCharacter.IsValid())
	{
		return;
	}

	UWorld* World = OwningCharacter->GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const FVector SpawnLocation = OwningCharacter->GetActorLocation() + OwningCharacter->GetActorForwardVector() * 100.f;
	if (ALensPickup* Pickup = World->SpawnActor<ALensPickup>(SpawnLocation, FRotator::ZeroRotator))
	{
		Pickup->LensDefinition = RemovedDefinition;
	}
}

FReply ULensGridInventoryWidget::HandleCellClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent, int32 X, int32 Y)
{
	if (!PointerEvent.IsMouseButtonDown(EKeys::LeftMouseButton) || !LensInventory.IsValid())
	{
		return FReply::Unhandled();
	}

	if (CarriedLensId.IsValid())
	{
		if (LensInventory->MoveLensToGrid(CarriedLensId, X, Y, CarriedLensRotation))
		{
			CarriedLensId = FGuid();
			CarriedLensRotation = 0;
		}
		// Failed placement (e.g. overlaps another lens) keeps carrying so the player can try elsewhere.
		return FReply::Handled();
	}

	TryPickUp(GetLensAt(X, Y));
	return FReply::Handled();
}

FReply ULensGridInventoryWidget::HandleHotbarSlotClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent, int32 SlotIndex)
{
	if (!PointerEvent.IsMouseButtonDown(EKeys::LeftMouseButton) || !LensInventory.IsValid())
	{
		return FReply::Unhandled();
	}

	if (CarriedLensId.IsValid())
	{
		if (LensInventory->MoveLensToHotbar(CarriedLensId, SlotIndex))
		{
			CarriedLensId = FGuid();
			CarriedLensRotation = 0;
		}
		return FReply::Handled();
	}

	TryPickUp(LensInventory->GetHotbarSlot(SlotIndex));
	return FReply::Handled();
}

FReply ULensGridInventoryWidget::HandleScrimClicked(const FGeometry& Geometry, const FPointerEvent& PointerEvent)
{
	if (!PointerEvent.IsMouseButtonDown(EKeys::LeftMouseButton) || !CarriedLensId.IsValid())
	{
		return FReply::Unhandled();
	}

	DropCarriedLensIntoWorld();
	return FReply::Handled();
}

FReply ULensGridInventoryWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	CursorPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply ULensGridInventoryWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Right-click rotates the carried lens from anywhere in the panel - cells/slots only react to
	// left-click (see HandleCellClicked etc.), so an unhandled right-click bubbles up to here.
	if (CarriedLensId.IsValid() && InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		CarriedLensRotation = (CarriedLensRotation + 1) % 4;
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

EVisibility ULensGridInventoryWidget::GetDraggedPreviewVisibility() const
{
	return CarriedLensId.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

EVisibility ULensGridInventoryWidget::GetPreviewCellVisibility(int32 X, int32 Y) const
{
	if (!LensInventory.IsValid())
	{
		return EVisibility::Collapsed;
	}
	const FLensDefinition* Definition = LensInventory->FindDefinition(CarriedLensId);
	if (Definition == nullptr)
	{
		return EVisibility::Collapsed;
	}

	for (const FIntPoint& Cell : ULensGridInventoryComponent::RotateShape(Definition->ShapeCells, CarriedLensRotation))
	{
		if (Cell.X == X && Cell.Y == Y)
		{
			return EVisibility::HitTestInvisible;
		}
	}
	return EVisibility::Collapsed;
}

FText ULensGridInventoryWidget::GetPreviewCellLabel(int32 X, int32 Y) const
{
	if (X != 0 || Y != 0 || !LensInventory.IsValid())
	{
		return FText::GetEmpty();
	}
	const FLensDefinition* Definition = LensInventory->FindDefinition(CarriedLensId);
	return Definition != nullptr ? MakeShortLabel(*Definition) : FText::GetEmpty();
}

FMargin ULensGridInventoryWidget::GetDraggedPreviewOffset() const
{
	// Anchors the shape's (0,0) cell under the cursor (with a half-cell nudge so the cursor feels
	// "inside" that cell) rather than centering the whole fixed-size preview box on it - otherwise
	// a small shape would visibly drift away from the cursor depending on where it sits within the
	// MaxPreviewDim bounding box.
	return FMargin(CursorPosition.X - CellSize * 0.5f, CursorPosition.Y - CellSize * 0.5f, 0.f, 0.f);
}

TSharedRef<SWidget> ULensGridInventoryWidget::MakeDraggedPreview()
{
	TSharedRef<SGridPanel> Grid = SNew(SGridPanel);
	for (int32 Y = 0; Y < MaxPreviewDim; ++Y)
	{
		for (int32 X = 0; X < MaxPreviewDim; ++X)
		{
			Grid->AddSlot(X, Y)
			[
				SNew(SBox)
				.WidthOverride(CellSize)
				.HeightOverride(CellSize)
				.Visibility_UObject(this, &ULensGridInventoryWidget::GetPreviewCellVisibility, X, Y)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(0.9f, 0.7f, 0.2f, 0.75f))
					.Padding(FMargin(1.f))
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_UObject(this, &ULensGridInventoryWidget::GetPreviewCellLabel, X, Y)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.ColorAndOpacity(FLinearColor::White)
						.Justification(ETextJustify::Center)
					]
				]
			];
		}
	}

	return SNew(SBox)
		.Visibility_UObject(this, &ULensGridInventoryWidget::GetDraggedPreviewVisibility)
		[
			Grid
		];
}

TSharedRef<SWidget> ULensGridInventoryWidget::MakeGridCell(int32 X, int32 Y)
{
	// Cells of the same lens butt up against each other with no gap - this outline is drawn only
	// on whichever of a cell's 4 sides actually borders empty space, the grid edge, or a different
	// lens (see GetCellEdgeVisibility), so a multi-cell lens reads as one outlined piece rather
	// than a grid of individually-outlined squares.
	constexpr float EdgeThickness = 2.f;
	const FLinearColor OutlineColor(0.03f, 0.03f, 0.03f, 0.9f);

	TSharedPtr<SBorder> CellBorder;
	TSharedRef<SWidget> Cell = SNew(SBox)
		.WidthOverride(CellSize)
		.HeightOverride(CellSize)
		[
			SNew(SOverlay)

			+ SOverlay::Slot()
			[
				SAssignNew(CellBorder, SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor_UObject(this, &ULensGridInventoryWidget::GetCellColor, X, Y)
				.OnMouseButtonDown(FPointerEventHandler::CreateUObject(this, &ULensGridInventoryWidget::HandleCellClicked, X, Y))
				.ToolTipText_UObject(this, &ULensGridInventoryWidget::GetCellTooltip, X, Y)
				// Without this, a label wider than the cell (a 2-3 digit focal length still
				// doesn't always fit a CellSize-px cell) paints past its own border into
				// neighbouring cells instead of being cut off - exactly what showed up as one
				// unbroken strip of text across the top of the grid.
				.Clipping(EWidgetClipping::ClipToBounds)
				.Padding(FMargin(1.f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_UObject(this, &ULensGridInventoryWidget::GetCellLabel, X, Y)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
					.ColorAndOpacity(FLinearColor::White)
					.Justification(ETextJustify::Center)
				]
			]

			+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Top)
			[
				SNew(SBox).HeightOverride(EdgeThickness)
				.Visibility_UObject(this, &ULensGridInventoryWidget::GetCellEdgeVisibility, X, Y, 0)
				[
					SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(OutlineColor)
				]
			]

			+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
			[
				SNew(SBox).HeightOverride(EdgeThickness)
				.Visibility_UObject(this, &ULensGridInventoryWidget::GetCellEdgeVisibility, X, Y, 1)
				[
					SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(OutlineColor)
				]
			]

			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill)
			[
				SNew(SBox).WidthOverride(EdgeThickness)
				.Visibility_UObject(this, &ULensGridInventoryWidget::GetCellEdgeVisibility, X, Y, 2)
				[
					SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(OutlineColor)
				]
			]

			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill)
			[
				SNew(SBox).WidthOverride(EdgeThickness)
				.Visibility_UObject(this, &ULensGridInventoryWidget::GetCellEdgeVisibility, X, Y, 3)
				[
					SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(OutlineColor)
				]
			]
		];

	GridCellBorders[Y * ULensGridInventoryComponent::GridWidth + X] = CellBorder;
	return Cell;
}

TSharedRef<SWidget> ULensGridInventoryWidget::MakeGrid()
{
	GridCellBorders.SetNum(ULensGridInventoryComponent::GridWidth * ULensGridInventoryComponent::GridHeight);

	TSharedRef<SGridPanel> Grid = SNew(SGridPanel);
	for (int32 Y = 0; Y < ULensGridInventoryComponent::GridHeight; ++Y)
	{
		for (int32 X = 0; X < ULensGridInventoryComponent::GridWidth; ++X)
		{
			Grid->AddSlot(X, Y)
			[
				MakeGridCell(X, Y)
			];
		}
	}

	return SNew(SBox)
		.WidthOverride(CellSize * ULensGridInventoryComponent::GridWidth)
		.HeightOverride(CellSize * ULensGridInventoryComponent::GridHeight)
		[
			Grid
		];
}

TSharedRef<SWidget> ULensGridInventoryWidget::MakeHotbarSlot(int32 SlotIndex, float SlotSize)
{
	return SNew(SBox)
		.WidthOverride(SlotSize)
		.HeightOverride(SlotSize)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor_UObject(this, &ULensGridInventoryWidget::GetHotbarSlotColor, SlotIndex)
			.OnMouseButtonDown(FPointerEventHandler::CreateUObject(this, &ULensGridInventoryWidget::HandleHotbarSlotClicked, SlotIndex))
			.Padding(FMargin(4.f))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_UObject(this, &ULensGridInventoryWidget::GetHotbarSlotLabel, SlotIndex)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
				.ColorAndOpacity(FLinearColor::White)
				.Justification(ETextJustify::Center)
				.AutoWrapText(true)
			]
		];
}

TSharedRef<SWidget> ULensGridInventoryWidget::MakeHotbar()
{
	// Slot 0 is "Current Lens" - the equip point UTP_CameraComponent actually reads from - shown
	// larger and labelled; slots 1-2 are smaller quick-switch favorites beside it (what the gamepad
	// D-pad cycle moves between).
	TSharedRef<SVerticalBox> CurrentLens = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("CURRENT LENS")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.7f))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeHotbarSlot(0, CurrentLensSlotSize)
		];

	TSharedRef<SHorizontalBox> Favorites = SNew(SHorizontalBox);
	for (int32 SlotIndex = 1; SlotIndex < ULensGridInventoryComponent::NumHotbarSlots; ++SlotIndex)
	{
		Favorites->AddSlot()
			.AutoWidth()
			.Padding(HotbarSlotPadding * 0.5f)
			[
				MakeHotbarSlot(SlotIndex, FavoriteSlotSize)
			];
	}

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 20.f, 0.f)
		[
			CurrentLens
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
		[
			Favorites
		];
}

TSharedRef<SWidget> ULensGridInventoryWidget::MakeCurrentCameraCard()
{
	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.08f))
		.Padding(FMargin(14.f, 8.f))
		.HAlign(HAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("CURRENT CAMERA")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
				.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.7f))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text_UObject(this, &ULensGridInventoryWidget::GetCurrentCameraText)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				.ColorAndOpacity(FLinearColor::White)
				.Justification(ETextJustify::Center)
			]
		];
}

TSharedRef<SWidget> ULensGridInventoryWidget::RebuildWidget()
{
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 24);

	TSharedRef<SWidget> Content = SNew(SOverlay)

		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f))
			.OnMouseButtonDown(FPointerEventHandler::CreateUObject(this, &ULensGridInventoryWidget::HandleScrimClicked))
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			// Warm dark brown rather than flat black - closer to a game-inventory panel, and a
			// canvas-and-leather photography backpack specifically.
			.BorderBackgroundColor(FLinearColor(0.08f, 0.06f, 0.04f, 0.97f))
			.Padding(FMargin(28.f))
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 4.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("BACKPACK")))
					.Font(TitleFont)
					.ColorAndOpacity(FLinearColor::White)
				]

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Click to pick up, click again to place, right-click to rotate. Click outside the panel to drop it in the world.")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
					.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.55f))
				]

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
				[
					MakeCurrentCameraCard()
				]

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 16.f)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.08f))
					.Padding(FMargin(6.f))
					[
						MakeGrid()
					]
				]

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					MakeHotbar()
				]
			]
		];

	return SNew(SConstraintCanvas)

		+ SConstraintCanvas::Slot()
		.Anchors(FAnchors(0.f, 0.f, 1.f, 1.f))
		.Offset(FMargin(0.f))
		[
			Content
		]

		+ SConstraintCanvas::Slot()
		.AutoSize(true)
		.Anchors(FAnchors(0.f, 0.f))
		.Alignment(FVector2D(0.f, 0.f))
		.Offset_UObject(this, &ULensGridInventoryWidget::GetDraggedPreviewOffset)
		[
			MakeDraggedPreview()
		];
}
