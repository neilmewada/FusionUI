#include <Fusion/Core.h>
#include <Fusion/Widgets.h>

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

using namespace Fusion;

class PopupSampleWindow : public FDecoratedBox
{
	FUSION_WIDGET(PopupSampleWindow, FDecoratedBox)
public:

	Ref<FLabel> status;
	int clicks = 0;

	// Whoever opens a non-blocking popup closes it, so it has to be remembered.
	WeakRef<FSurface> nonBlockingPopup;

	void SetStatus(const FString& text)
	{
		status->Text(text);
	}

	static FRect GetAnchor(FButton* button)
	{
		return button->GetGlobalTransform().TransformAABB(FRect(FVec2(), button->GetLayoutSize()));
	}

	// Its first button opens the same popup again from inside this one, to show nesting.
	void OpenPanel(FButton* button, EPopupPolicy policy)
	{
		Ref<FDecoratedBox> content;

		FAssignNew(FDecoratedBox, content)
		.Style("PopupPanel")
		.Child(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.Spacing(6)
			(
				FNew(FTextButton)
				.Text("Open nested")
				.Style("Button/Primary")
				.MinWidth(160)
				.Height(32)
				.OnClick([this, policy] (FButton* nestedButton)
				{
					OpenPanel(nestedButton, policy);
				}),

				FNew(FTextButton)
				.Text("Close")
				.Style("Button/Secondary")
				.Height(32)
				.OnClick([] (FButton* closeButton)
				{
					closeButton->GetParentSurface()->Close();
				})
			)
		);

		FPopupOptions options;
		options.Anchor = GetAnchor(button);
		options.Policy = policy;

		// Native popups cannot fit their content yet.
		if (policy == EPopupPolicy::PreferNative)
			options.Size = FVec2(176, 86);

		GetApplication()->GetPopupManager()->OpenPopup(button->GetParentSurface(), content, options);
	}

	void OpenTypingPopup(FButton* button)
	{
		Ref<FDecoratedBox> content;

		FAssignNew(FDecoratedBox, content)
		.Style("PopupPanel")
		.Child(
			FNew(FTextInput)
			.Style("TextInput/Base")
			.Placeholder("Click and type...")
			.OnTextSubmitted([this] (const FString& text)
			{
				SetStatus(FString("Submitted: ") + text);
			})
			.OnTextCanceled([this] (const FString&)
			{
				SetStatus("Canceled");
			})
		);

		FPopupOptions options;
		options.Anchor = GetAnchor(button);
		// A text input takes all the width it can get, so only the height is measured.
		options.Size = FVec2(240, 0);
		options.AcceptsKeyboard = true;

		GetApplication()->GetPopupManager()->OpenPopup(button->GetParentSurface(), content, options);
	}

	void ToggleNonBlockingPopup(FButton* button)
	{
		if (Ref<FSurface> popup = nonBlockingPopup.Lock(); popup && !popup->IsClosing())
		{
			popup->Close();
			return;
		}

		Ref<FDecoratedBox> content;

		FAssignNew(FDecoratedBox, content)
		.Style("PopupPanel")
		.Child(
			FNew(FLabel)
			.Text("The window still works. Click the button again to close.")
			.Style("Label/Text")
		);

		FPopupOptions options;
		options.Anchor = GetAnchor(button);
		options.Policy = EPopupPolicy::PreferOverlay;
		options.BlocksBackground = false;

		nonBlockingPopup = GetApplication()->GetPopupManager()->OpenPopup(button->GetParentSurface(), content, options);
	}

	void Construct() override
	{
		Super::Construct();

		Name("Popup Samples");

		auto openOverlay = [this] (FButton* button) { OpenPanel(button, EPopupPolicy::PreferOverlay); };
		auto openNative = [this] (FButton* button) { OpenPanel(button, EPopupPolicy::PreferNative); };

		Child(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.HAlign(EHAlign::Fill)
			.VAlign(EVAlign::Fill)
			.Spacing(10)
			(
				FNew(FTextInput)
				.Style("TextInput/Base")
				.Placeholder("Type here, then open a popup: this keeps the focus"),

				FNew(FLabel)
				.Text("Blocking: click outside or press Escape to close")
				.Style("Label/Text"),

				FNew(FHorizontalStack)
				.Spacing(10)
				(
					FNew(FTextButton)
					.Text("Overlay")
					.Style("Button/Primary")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(openOverlay),

					FNew(FTextButton)
					.Text("Native")
					.Style("Button/Primary")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(openNative),

					FNew(FTextButton)
					.Text("With text input")
					.Style("Button/Primary")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(FUSION_HANDLER(this, OpenTypingPopup))
				),

				FNew(FLabel)
				.Text("Non-blocking: only its button closes it")
				.Style("Label/Text"),

				FNew(FHorizontalStack)
				.Spacing(10)
				(
					FNew(FTextButton)
					.Text("Toggle non-blocking")
					.Style("Button/Secondary")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(FUSION_HANDLER(this, ToggleNonBlockingPopup)),

					FNew(FTextButton)
					.Text("Count clicks")
					.Style("Button/Secondary")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick([this]
					{
						clicks++;
						SetStatus(FString::Format("Clicks: {}", clicks));
					})
				),

				FNew(FLabel)
				.Assign(status)
				.Text("Ready")
				.Style("Label/Text"),

				FNew(FWidget)
				.FillRatio(1.0f),

				FNew(FLabel)
				.Text("Placement: overlays flip and slide to stay in the window, native popups may leave it")
				.Style("Label/Text"),

				FNew(FHorizontalStack)
				(
					FNew(FTextButton)
					.Text("Overlay")
					.Style("Button/Secondary")
					.Width(90)
					.Height(32)
					.OnClick(openOverlay),

					FNew(FWidget)
					.FillRatio(1.0f),

					FNew(FTextButton)
					.Text("Native")
					.Style("Button/Secondary")
					.Width(90)
					.Height(32)
					.OnClick(openNative),

					FNew(FTextButton)
					.Text("Overlay")
					.Style("Button/Secondary")
					.Margin(FMargin(10, 0, 0, 0))
					.Width(90)
					.Height(32)
					.OnClick(openOverlay)
				)
			)
		);
	}
};

int main(int argc, char* argv[])
{
	FApplication app(argc, argv);

	Ref<FTheme> theme = app.CreateMainTheme();

	theme->MergeStyleSheet(FUSION_STYLE_SHEET
	{
		FPen FocusOutline = FPen::Solid(FColor(0.47f, 0.73f, 1.0f, 0.85f)).Thickness(2.0f);

		FUSION_STYLE(PopupSampleWindow, "PopupSampleWindow", Background, Padding)
		{
			Background = FColor(0.13f, 0.13f, 0.15f);
			Padding    = FMargin(1, 1, 1, 1) * 15;
		}

		FUSION_STYLE(FDecoratedBox, "PopupPanel", Background, Border, Padding)
		{
			Background = FColor(0.18f, 0.18f, 0.21f);
			Border     = FColor(0.38f, 0.38f, 0.43f);
			Padding    = FMargin(1, 1, 1, 1) * 8;
		}

		FUSION_STYLE(FLabel, "Label/Text", Color)
		{
			Color = FColor(0.75f, 0.75f, 0.80f);
		}

		FUSION_STYLE(FButton, "Button/Base", Shape, Outline, OutlineOffset)
		{
			Shape = FRoundedRectangle(5.0f);
			OutlineOffset = 0;

			FUSION_ON(FocusVisible)
			{
				Outline = FocusOutline;
				OutlineOffset = 2.5f;
			}
		}

		FUSION_STYLE(FButton, "Button/Primary", Background, Border)
		{
			Extends("Button/Base");
			Background = FColor(0.23f, 0.51f, 0.96f);
			Border     = FColor(0.16f, 0.40f, 0.82f);

			FUSION_ON(Hovered)
			{
				Background = FColor(0.38f, 0.65f, 0.98f);
			}
			FUSION_ON(Pressed, Hovered)
			{
				Background = FColor(0.11f, 0.31f, 0.85f);
			}
		}

		FUSION_STYLE(FButton, "Button/Secondary", Background, Border)
		{
			Extends("Button/Base");
			Background = FColor(0.22f, 0.22f, 0.25f);
			Border     = FColor(0.38f, 0.38f, 0.43f);

			FUSION_ON(Hovered)
			{
				Background = FColor(0.29f, 0.29f, 0.33f);
			}
			FUSION_ON(Pressed, Hovered)
			{
				Background = FColor(0.16f, 0.16f, 0.19f);
			}
		}

		FUSION_STYLE(FLabel, "Button/Primary/Label", Color)
		{
			Color = FColors::White;
		}

		FUSION_STYLE(FLabel, "Button/Secondary/Label", Color)
		{
			Color = FColors::White;
		}

		FUSION_STYLE(FTextInput, "TextInput/Base", Shape, Background, Border, Padding, Font,
			TextColor, PlaceholderColor, SelectionColor, CursorColor)
		{
			Shape            = FRoundedRectangle(5.0f);
			Background       = FColor(0.10f, 0.10f, 0.12f);
			Border           = FColor(0.30f, 0.30f, 0.34f);
			Padding          = FMargin(8, 6, 8, 6);
			Font             = FFont::Regular(FFont::kDefaultFamilyName, 14);
			TextColor        = FColors::White;
			PlaceholderColor = FColor(0.45f, 0.45f, 0.50f);
			SelectionColor   = FColor(0.23f, 0.51f, 0.96f, 0.45f);
			CursorColor      = FColors::White;

			FUSION_ON(Focused)
			{
				Border = FColor(0.47f, 0.73f, 1.0f, 0.85f);
			}
		}
	});

	app.CreateMainWindow<PopupSampleWindow>();

#if FUSION_PLATFORM_MAC
	app.SetInitialWindowSize(800, 600);
#else
	app.SetInitialWindowSize(1200, 900);
#endif

	return app.Run();
}
