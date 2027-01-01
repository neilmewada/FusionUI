#include <Fusion/Core.h>
#include <Fusion/Widgets.h>

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

using namespace Fusion;

class SampleWindow : public FScrollBox
{
	FUSION_WIDGET(SampleWindow, FScrollBox)
public:

	void Construct() override
	{
		Super::Construct();

		Style("Window");

		Name("Text Samples");

		CanScrollVertical(true);
		CanScrollHorizontal(false);

		Child(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.HAlign(EHAlign::Fill)
			.VAlign(EVAlign::Fill)
			.Spacing(10)
			.Name("RootStack")
			(
				FNew(FWidget)
				.Height(120),

				FNew(FExpanderBox)
				.Title("Expander Box")
				.Child(
					FNew(FVerticalStack)
					(
						FNew(FLabel)
						.Text("Header")
						.FontSize(16),

						FNew(FLabel)
						.Text("Section Title")
						.FontSize(12),

						FNew(FLabel)
						.Text("This is the content body.")
						.FontSize(10)
					)
				),

				FNew(FHorizontalStack)
				.ContentHAlign(EHAlign::Center)
				.ContentVAlign(EVAlign::Center)
				.Spacing(10)
				(
					FNew(FTextButton)
					.FillRatio(1.0f)
					.Height(32)
					.Text("Primary")
					.Style("Button.Accent")
					.OnClick([this] { m_Button->Enabled(!m_Button->Enabled()); }),

					FNew(FTextButton)
					.FillRatio(1.0f)
					.Height(32)
					.Text("Secondary"),

					FAssignNew(FTextButton, m_Button)
					.FillRatio(1.0f)
					.Height(32)
					.Text("Destructive")
					.Style("Button.Accent")
				),

				FNew(FWidget)
				.FillRatio(1.0f)
			)
		);
	}

	SampleWindow()
	{
	}

	Ref<FTextButton> m_Button;
};

int main(int argc, char* argv[])
{
	FApplication app(argc, argv);

	app.SetTheme<FHeliumDarkTheme>();
	app.CreateMainWindow<SampleWindow>();

#if FUSION_PLATFORM_MAC
	app.SetInitialWindowSize(800, 600);
#else
	app.SetInitialWindowSize(1400, 1200);
#endif

	return app.Run();
}

