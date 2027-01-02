#include "AnimationDemos.h"
#include "BasicDemos.h"
#include "CurveDemos.h"
#include "GradientDemos.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

class PaintingSampleWindow : public FScrollBox
{
	FUSION_WIDGET(PaintingSampleWindow, FScrollBox)
public:

	void Construct() override
	{
		Super::Construct();

		Name("Painting Samples");

		MinWidth(500);
		MinHeight(400);

		CanScrollVertical(true);
		CanScrollHorizontal(false);

		Child(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.HAlign(EHAlign::Fill)
			.Spacing(12)
			(
				CreateRow(
					CreateCard("Curves", FNew(CurvesDemo).Height(kDemoHeight)),
					CreateCard("Waves", FNew(WavesDemo).AlwaysPlays(true).Duration(6.0f).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Live chart", FNew(LiveChartDemo).AlwaysPlays(true).Duration(12.0f).Height(kDemoHeight)),
					CreateCard("Stacked areas", FNew(StackedAreasDemo).AlwaysPlays(true).Duration(10.0f).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Aurora", FNew(AuroraDemo).AlwaysPlays(true).Duration(16.0f).Height(kTallDemoHeight)),
					CreateCard("Orbs", FNew(OrbsDemo).AlwaysPlays(true).Duration(16.0f).Height(kTallDemoHeight))
				),

				CreateRow(
					CreateCard("Glowing border", FNew(GlowingBorderDemo).AlwaysPlays(true).Duration(12.0f).Height(kTallDemoHeight)),
					CreateCard("Light tiles (point at them to move the light)", FNew(LightTilesDemo).AlwaysPlays(true).Duration(16.0f).Height(kTallDemoHeight))
				),

				CreateRow(
					CreateCard("Progress rings", FNew(ProgressRingsDemo).AlwaysPlays(true).Duration(6.0f).Height(kDemoHeight)),
					CreateCard("Circle reveal (point at it to play)", FNew(CircleRevealDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Loading spinners", FNew(SpinnersDemo).AlwaysPlays(true).Height(kDemoHeight)),
					CreateCard("Shape morph (point at it to play)", FNew(ShapeMorphDemo).Duration(6.0f).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Shapes", FNew(ShapesDemo).Height(kDemoHeight)),
					CreateCard("Paths", FNew(PathsDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Gradient brushes", FNew(GradientBrushesDemo).Height(kDemoHeight)),
					CreateCard("Gradient and moving pens (point at it to play)", FNew(GradientPensDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Pens (flat and round ends)", FNew(PensDemo).Height(kDemoHeight)),
					CreateCard("Transforms (point at it to play)", FNew(TransformsDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Clipping", FNew(ClippingDemo).Height(kDemoHeight)),
					CreateCard("Images", FNew(ImagesDemo).Height(kDemoHeight))
				),

				CreateRow(
					CreateCard("Analog clock", FNew(ClockDemo).AlwaysPlays(true).Height(kDemoHeight)),
					CreateCard("Text", FNew(TextDemo).Height(kDemoHeight))
				),

				CreateCard("Opacity (each piece fades on its own, so overlaps show through)",
					FNew(FHorizontalStack)
					.Spacing(12)
					(
						CreateOpacityExample("100%", FNew(OpacityDemo)),
						CreateOpacityExample("50%", FNew(OpacityDemo).Opacity(0.5f)),
						CreateOpacityExample("25%", FNew(OpacityDemo).Opacity(0.25f)),
						CreateOpacityExample("50% inside 50%", FNew(FDecoratedBox).Opacity(0.5f).Child(FNew(OpacityDemo).Opacity(0.5f))),
						CreateOpacityExample("Point at it to fade", FNew(OpacityDemo).FadesOnHover(true))
					)
				)
			)
		);
	}

private:

	static constexpr f32 kDemoHeight = 110.0f;
	static constexpr f32 kTallDemoHeight = 180.0f;

	FDecoratedBox& CreateCard(const FString& title, FWidget& demo)
	{
		return FNew(FDecoratedBox)
			.Style("Card")
			.Child(
				FNew(FVerticalStack)
				.ContentHAlign(EHAlign::Fill)
				.HAlign(EHAlign::Fill)
				.Spacing(10)
				(
					FNew(FLabel)
					.Text(title),

					demo
				)
			);
	}

	//! @brief The caption is not part of the example, so that it doesn't fade with it.
	FWidget& CreateOpacityExample(const FString& caption, FWidget& example)
	{
		return FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.Spacing(4)
			.FillRatio(1.0f)
			(
				example.Height(kDemoHeight - 22.0f),

				FNew(FLabel)
				.Text(caption)
				.Style("Caption")
				.HAlign(EHAlign::Center)
			);
	}

	FHorizontalStack& CreateRow(FWidget& left, FWidget& right)
	{
		return FNew(FHorizontalStack)
			.Spacing(12)
			(
				left.FillRatio(1.0f),
				right.FillRatio(1.0f)
			);
	}
};

class PaintingSampleTheme : public FHeliumDarkTheme
{
	FUSION_CLASS(PaintingSampleTheme, FHeliumDarkTheme)
public:

	void InitStyles() override
	{
		Super::InitStyles();

		MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(PaintingSampleWindow, "PaintingSampleWindow", Background, ContentPadding)
			{
				Extends("FScrollBox");

				Background     = theme->Get(WindowColor);
				ContentPadding = FMargin(1, 1, 1, 1) * 12.0f;
			}

			FUSION_STYLE(FDecoratedBox, "Card", Background, Shape, Padding)
			{
				Background = theme->Get(PanelColor);
				Shape      = FRoundedRectangle(theme->Get(CornerRadius));
				Padding    = FMargin(1, 1, 1, 1) * 12.0f;
			}

			FUSION_STYLE(FLabel, "Caption", Font, Color)
			{
				Font  = FFont::Regular(FFont::kDefaultFamilyName, 11);
				Color = theme->Get(FHeliumTheme::MutedTextColor);
			}

			FUSION_STYLE(PaintDemo, "PaintDemo", TextColor, LineColor, FillColor)
			{
				TextColor = theme->Get(FHeliumTheme::MutedTextColor);
				LineColor = theme->Get(FHeliumTheme::TextColor);
				FillColor = theme->Get(FHeliumTheme::AccentColor);
			}
		});
	}
};

int main(int argc, char* argv[])
{
	FApplication app(argc, argv);

	app.SetTheme<PaintingSampleTheme>();

	app.CreateMainWindow<PaintingSampleWindow>();

#if FUSION_PLATFORM_MAC
	app.SetInitialWindowSize(900, 800);
#else
	app.SetInitialWindowSize(1350, 1200);
#endif

	return app.Run();
}
