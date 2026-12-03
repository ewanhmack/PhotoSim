#include "ViewfinderWidget.h"
#include "TP_CameraComponent.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "WidgetHelpers.h"

namespace
{

	TSharedRef<SWidget> MakeCornerBracket(EHorizontalAlignment HAlign, EVerticalAlignment VAlign)
	{
		const float ArmLength = 34.f;
		const float Thickness = 3.f;
		const FLinearColor BracketColor = FLinearColor(1.f, 1.f, 1.f, 0.85f);

		return SNew(SBox)
			.WidthOverride(ArmLength)
			.HeightOverride(ArmLength)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				.HAlign(HAlign_Fill)
				.VAlign(VAlign)
				[
					SNew(SBox)
					.HeightOverride(Thickness)
					[
						MakeFlatColorBox(BracketColor)
					]
				]
				+ SOverlay::Slot()
				.HAlign(HAlign)
				.VAlign(VAlign_Fill)
				[
					SNew(SBox)
					.WidthOverride(Thickness)
					[
						MakeFlatColorBox(BracketColor)
					]
				]
			];
	}

	constexpr float MaskExtent = 2000.f;
}

void UViewfinderWidget::SetOwningCamera(UTP_CameraComponent* InCamera)
{
	OwningCamera = InCamera;
}

void UViewfinderWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	CachedViewportSize = MyGeometry.GetLocalSize();

	if (GFrameCounter % 90 == 0)
	{
		const float Scale = GetFrameScale();
		UE_LOG(LogTemp, Warning, TEXT("[ViewfinderDiag] CachedViewportSize=(%.1f,%.1f) Scale=%.3f FrameSize=(%.1f,%.1f) MaskOuterSize=(%.1f,%.1f) Roll=%.1f"),
			CachedViewportSize.X, CachedViewportSize.Y, Scale,
			GetFrameWidth().Get(), GetFrameHeight().Get(),
			GetMaskOuterWidth().Get(), GetMaskOuterHeight().Get(),
			OwningCamera.IsValid() ? OwningCamera->GetRollDegrees() : -1.f);
	}
}

TOptional<FSlateRenderTransform> UViewfinderWidget::GetFrameRenderTransform() const
{
	const float RollDegrees = OwningCamera.IsValid() ? OwningCamera->GetRollDegrees() : 0.f;
	return FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(RollDegrees)));
}

float UViewfinderWidget::GetFrameScale() const
{
	const float RollDegrees = OwningCamera.IsValid() ? OwningCamera->GetRollDegrees() : 0.f;
	const float CosTheta = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(RollDegrees)));
	const float SinTheta = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(RollDegrees)));

	const float W = CachedViewportSize.X;
	const float H = CachedViewportSize.Y;

	const float ScaleForWidth = W / (W * CosTheta + H * SinTheta);
	const float ScaleForHeight = H / (H * CosTheta + W * SinTheta);
	return FMath::Min(ScaleForWidth, ScaleForHeight);
}

FOptionalSize UViewfinderWidget::GetFrameWidth() const
{
	return FOptionalSize(CachedViewportSize.X * GetFrameScale());
}

FOptionalSize UViewfinderWidget::GetFrameHeight() const
{
	return FOptionalSize(CachedViewportSize.Y * GetFrameScale());
}

FOptionalSize UViewfinderWidget::GetMaskOuterWidth() const
{
	return FOptionalSize(GetFrameWidth().Get() + MaskExtent * 2.f);
}

FOptionalSize UViewfinderWidget::GetMaskOuterHeight() const
{
	return FOptionalSize(GetFrameHeight().Get() + MaskExtent * 2.f);
}

TSharedRef<SWidget> UViewfinderWidget::MakeRuleOfThirdsGrid() const
{
	const float LineThickness = 1.f;
	const FLinearColor LineColor = FLinearColor(1.f, 1.f, 1.f, 0.35f);

	TSharedRef<SWidget> VerticalLines =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(LineThickness)[ MakeFlatColorBox(LineColor) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(LineThickness)[ MakeFlatColorBox(LineColor) ]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f);

	TSharedRef<SWidget> HorizontalLines =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(LineThickness)[ MakeFlatColorBox(LineColor) ]
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(LineThickness)[ MakeFlatColorBox(LineColor) ]
		]
		+ SVerticalBox::Slot().FillHeight(1.f);

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			VerticalLines
		]
		+ SOverlay::Slot()
		[
			HorizontalLines
		];
}

FText UViewfinderWidget::GetFocalLengthText() const
{
	return OwningCamera.IsValid() ? OwningCamera->GetFocalLengthText() : FText::GetEmpty();
}

FText UViewfinderWidget::GetApertureText() const
{
	return OwningCamera.IsValid() ? OwningCamera->GetApertureText() : FText::GetEmpty();
}

FText UViewfinderWidget::GetShutterSpeedText() const
{
	return OwningCamera.IsValid() ? OwningCamera->GetShutterSpeedText() : FText::GetEmpty();
}

FText UViewfinderWidget::GetISOText() const
{
	return OwningCamera.IsValid() ? OwningCamera->GetISOText() : FText::GetEmpty();
}

FText UViewfinderWidget::GetFocusDistanceText() const
{
	return OwningCamera.IsValid() ? OwningCamera->GetFocusDistanceText() : FText::GetEmpty();
}

FText UViewfinderWidget::GetExposureModeText() const
{
	return OwningCamera.IsValid() ? OwningCamera->GetExposureModeDisplayText() : FText::GetEmpty();
}

FText UViewfinderWidget::GetFilmShotCounterText() const
{
	return OwningCamera.IsValid() ? OwningCamera->GetFilmShotCounterText() : FText::GetEmpty();
}

EVisibility UViewfinderWidget::GetFilmShotCounterVisibility() const
{
	return (OwningCamera.IsValid() && OwningCamera->IsFilmBody())
		? EVisibility::Visible : EVisibility::Collapsed;
}

float UViewfinderWidget::GetFocusFraction() const
{
	if (!OwningCamera.IsValid())
	{
		return 0.f;
	}

	const float Min = FMath::Max(OwningCamera->MinFocusDistance, 1.f);
	const float Max = FMath::Max(OwningCamera->MaxFocusDistance, Min + 1.f);
	const float Current = FMath::Clamp(OwningCamera->FocalDistance, Min, Max);

	const float LogMin = FMath::Loge(Min);
	const float LogMax = FMath::Loge(Max);
	const float LogCurrent = FMath::Loge(Current);

	return (LogCurrent - LogMin) / FMath::Max(LogMax - LogMin, KINDA_SMALL_NUMBER);
}

FMargin UViewfinderWidget::GetFocusMarkerPadding() const
{
	const float BarWidth = 160.f;
	const float MarkerWidth = 3.f;
	const float Offset = GetFocusFraction() * (BarWidth - MarkerWidth);
	return FMargin(Offset, 0.f, 0.f, 0.f);
}

TSharedRef<SWidget> UViewfinderWidget::MakeFocusBar() const
{
	const float BarWidth = 160.f;
	const float BarHeight = 4.f;
	const float MarkerWidth = 3.f;
	const float MarkerHeight = 14.f;

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(STextBlock)
			.Text_UObject(this, &UViewfinderWidget::GetFocusDistanceText)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
			.ColorAndOpacity(FLinearColor(0.1f, 1.f, 0.2f, 0.95f))
		]

		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(BarWidth)
			.HeightOverride(MarkerHeight)
			[
				SNew(SOverlay)

				+ SOverlay::Slot().VAlign(VAlign_Center)
				[
					SNew(SBox)
					.HeightOverride(BarHeight)
					[
						MakeFlatColorBox(FLinearColor(1.f, 1.f, 1.f, 0.3f))
					]
				]

				+ SOverlay::Slot()
				.HAlign(HAlign_Left)
				.Padding(TAttribute<FMargin>::CreateLambda([this]() { return GetFocusMarkerPadding(); }))
				[
					SNew(SBox)
					.WidthOverride(MarkerWidth)
					.HeightOverride(MarkerHeight)
					[
						MakeFlatColorBox(FLinearColor(0.1f, 1.f, 0.2f, 1.f))
					]
				]
			]
		];
}

TSharedRef<SWidget> UViewfinderWidget::MakeExposureReadout() const
{
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 14);
	const FLinearColor TextColor = FLinearColor(0.1f, 1.f, 0.2f, 0.95f);

	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)
		[
			SNew(STextBlock).Text_UObject(this, &UViewfinderWidget::GetApertureText).Font(Font).ColorAndOpacity(TextColor)
		]

		+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)
		[
			SNew(STextBlock).Text_UObject(this, &UViewfinderWidget::GetShutterSpeedText).Font(Font).ColorAndOpacity(TextColor)
		]

		+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)
		[
			SNew(STextBlock).Text_UObject(this, &UViewfinderWidget::GetISOText).Font(Font).ColorAndOpacity(TextColor)
		]

		+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)
		[
			SNew(STextBlock)
			.Visibility_UObject(this, &UViewfinderWidget::GetFilmShotCounterVisibility)
			.Text_UObject(this, &UViewfinderWidget::GetFilmShotCounterText)
			.Font(Font)
			.ColorAndOpacity(TextColor)
		];
}

TSharedRef<SWidget> UViewfinderWidget::MakeFramingGuides() const
{
	return SNew(SOverlay)

		+ SOverlay::Slot().Padding(FMargin(0.f, 24.f))
		[
			MakeRuleOfThirdsGrid()
		]

		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(28.f)[ MakeCornerBracket(HAlign_Left, VAlign_Top) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(28.f)[ MakeCornerBracket(HAlign_Right, VAlign_Top) ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(28.f)[ MakeCornerBracket(HAlign_Left, VAlign_Bottom) ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(28.f)[ MakeCornerBracket(HAlign_Right, VAlign_Bottom) ]

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(2.f)
			.HeightOverride(24.f)
			[
				MakeFlatColorBox(FLinearColor(1.f, 1.f, 1.f, 0.6f))
			]
		];
}

TSharedRef<SWidget> UViewfinderWidget::MakeFrame() const
{

	const float BorderThickness = 2.f;
	const FLinearColor BorderColor = FLinearColor(1.f, 1.f, 1.f, 0.6f);

	return SNew(SOverlay)
		+ SOverlay::Slot().VAlign(VAlign_Top)[ SNew(SBox).HeightOverride(BorderThickness)[ MakeFlatColorBox(BorderColor) ] ]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)[ SNew(SBox).HeightOverride(BorderThickness)[ MakeFlatColorBox(BorderColor) ] ]
		+ SOverlay::Slot().HAlign(HAlign_Left)[ SNew(SBox).WidthOverride(BorderThickness)[ MakeFlatColorBox(BorderColor) ] ]
		+ SOverlay::Slot().HAlign(HAlign_Right)[ SNew(SBox).WidthOverride(BorderThickness)[ MakeFlatColorBox(BorderColor) ] ]
		+ SOverlay::Slot()[ MakeFramingGuides() ];
}

TSharedRef<SWidget> UViewfinderWidget::MakeRotationMask() const
{

	auto MakeCorner = [] { return SNew(SBox).WidthOverride(MaskExtent).HeightOverride(MaskExtent)[ MakeFlatColorBox(FLinearColor::Black) ]; };

	return SNew(SBox)
		.WidthOverride_UObject(this, &UViewfinderWidget::GetMaskOuterWidth)
		.HeightOverride_UObject(this, &UViewfinderWidget::GetMaskOuterHeight)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ MakeCorner() ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ MakeFlatColorBox(FLinearColor::Black) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeCorner() ]
			]

			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(MaskExtent)[ MakeFlatColorBox(FLinearColor::Black) ] ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ SNew(SSpacer) ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(MaskExtent)[ MakeFlatColorBox(FLinearColor::Black) ] ]
			]

			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ MakeCorner() ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ MakeFlatColorBox(FLinearColor::Black) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakeCorner() ]
			]
		];
}

TSharedRef<SWidget> UViewfinderWidget::RebuildWidget()
{
	return SNew(SOverlay)

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SOverlay)
			.RenderTransform_UObject(this, &UViewfinderWidget::GetFrameRenderTransform)
			.RenderTransformPivot(FVector2D(0.5f, 0.5f))

			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				MakeRotationMask()
			]

			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox)
				.WidthOverride_UObject(this, &UViewfinderWidget::GetFrameWidth)
				.HeightOverride_UObject(this, &UViewfinderWidget::GetFrameHeight)
				[
					MakeFrame()
				]
			]
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(16.f, 0.f, 0.f, 34.f))
		[
			SNew(STextBlock)
			.Text_UObject(this, &UViewfinderWidget::GetFocalLengthText)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			.ColorAndOpacity(FLinearColor(0.1f, 1.f, 0.2f, 0.95f))
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 16.f, 34.f))
		[
			MakeExposureReadout()
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 0.f, 72.f))
		[
			MakeFocusBar()
		];
}
