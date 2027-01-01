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

	// Whoever opens a non-blocking popup closes it, so they have to be remembered.
	WeakRef<FPopup> nonBlockingOverlay;
	WeakRef<FPopup> nonBlockingNative;

	// What the right-click menu shows and changes.
	bool showGrid = true;
	int alignment = 0;

	void SetStatus(const FString& text)
	{
		status->Text(text);
	}

	// Its first button opens the same popup again from inside this one, to show nesting.
	void OpenPanel(FButton* button, EPopupPolicy policy)
	{
		Ref<FPopup> popup;

		FAssignNew(FPopup, popup)
		.Style("PopupPanel")
		.Policy(policy)
		.Child(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.Spacing(6)
			(
				FNew(FTextButton)
				.Text("Open nested")
				.Style("Button.Accent")
				.MinWidth(160)
				.Height(32)
				.OnClick([this, policy] (FButton* nestedButton)
				{
					OpenPanel(nestedButton, policy);
				}),

				FNew(FTextButton)
				.Text("Close")
				.Style("FButton")
				.Height(32)
				.OnClick([] (FButton* closeButton)
				{
					closeButton->GetParentSurface()->Close();
				})
			)
		);

		popup->Open(button);
	}

	void OpenTypingPopup(FButton* button, EPopupPolicy policy)
	{
		Ref<FPopup> popup;

		FAssignNew(FPopup, popup)
		.Style("PopupPanel")
		.Policy(policy)
		.AcceptsKeyboard(true)
		.Width(240) // A text input takes all the width it can get.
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

		popup->Open(button);
	}

	void ToggleNonBlockingPopup(FButton* button, EPopupPolicy policy, WeakRef<FPopup>& openPopup)
	{
		if (Ref<FPopup> oldPopup = openPopup.Lock())
		{
			oldPopup->Close();
			return;
		}

		Ref<FPopup> popup;

		FAssignNew(FPopup, popup)
		.Style("PopupPanel")
		.Policy(policy)
		.BlocksBackground(false)
		.Child(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.Spacing(6)
			(
				FNew(FLabel)
				.Text("The window still works. Click the button again to close.")
				.Style("Label/Text"),

				// Only possible from a non-blocking popup: popups inside a blocking one always open as its type.
				FNew(FTextButton)
				.Text("Open native from here")
				.Style("Button.Accent")
				.Height(32)
				.OnClick([this] (FButton* nestedButton)
				{
					OpenPanel(nestedButton, EPopupPolicy::PreferNative);
				})
			)
		);

		if (popup->Open(button))
			openPopup = popup;
	}

	// Its last item opens the same menu again, to show that submenus can go as deep as needed.
	FMenu& CreateRecentMenu()
	{
		return FNew(FMenu)
		(
			FNew(FMenuItem)
			.Text("Notes.txt")
			.OnClick([this] (FButton*) { SetStatus("Notes.txt"); }),

			FNew(FMenuItem)
			.Text("Photo.png")
			.OnClick([this] (FButton*) { SetStatus("Photo.png"); }),

			FNew(FMenuItem)
			.Text("More")
			.SubMenu(FUSION_HANDLER(this, CreateRecentMenu))
		);
	}

	FEventReply OnMouseButtonUp(FMouseEvent& event) override
	{
		if (!event.IsRightButton())
			return Super::OnMouseButtonUp(event);

		FNew(FMenu)
		(
			FNew(FMenuItem)
			.Text("New File")
			.Icon("embed:/Icons/File.png")
			.OnClick([this] (FButton*) { SetStatus("New File"); }),

			FNew(FMenuItem)
			.Text("New Folder")
			.Icon("embed:/Icons/Folder.png")
			.OnClick([this] (FButton*) { SetStatus("New Folder"); }),

			FNew(FMenuItem)
			.Text("Paste")
			.Enabled(false),

			FNew(FMenuItem)
			.Text("Open Recent")
			.SubMenu(FUSION_HANDLER(this, CreateRecentMenu)),

			FNew(FMenuSection),

			// Clicking only the check keeps the menu open. Clicking the rest of the item closes it.
			FNew(FMenuItem)
			.Text("Show Grid")
			.CheckType(EMenuItemCheck::CheckBox)
			.IsChecked([this] { return showGrid; })
			.OnClick([this] (FButton*)
			{
				showGrid = !showGrid;
				SetStatus(showGrid ? "Grid shown" : "Grid hidden");
			}),

			FNew(FMenuSection)
			.Title("Alignment"),

			FNew(FMenuItem)
			.Text("Align Left")
			.CheckType(EMenuItemCheck::Radio)
			.IsChecked([this] { return alignment == 0; })
			.OnClick([this] (FButton*) { alignment = 0; SetStatus("Align Left"); }),

			FNew(FMenuItem)
			.Text("Align Center")
			.CheckType(EMenuItemCheck::Radio)
			.IsChecked([this] { return alignment == 1; })
			.OnClick([this] (FButton*) { alignment = 1; SetStatus("Align Center"); }),

			FNew(FMenuItem)
			.Text("Align Right")
			.CheckType(EMenuItemCheck::Radio)
			.IsChecked([this] { return alignment == 2; })
			.OnClick([this] (FButton*) { alignment = 2; SetStatus("Align Right"); })
		)
		.OpenAt(GetParentSurface(), event.MousePosition);

		return FEventReply::Handled();
	}

	void Construct() override
	{
		Super::Construct();

		Name("Popup Samples");

		Style("Window");

		auto openOverlay = [this] (FButton* button) { OpenPanel(button, EPopupPolicy::PreferOverlay); };
		auto openNative = [this] (FButton* button) { OpenPanel(button, EPopupPolicy::PreferNative); };
		auto typeInOverlay = [this] (FButton* button) { OpenTypingPopup(button, EPopupPolicy::PreferOverlay); };
		auto typeInNative = [this] (FButton* button) { OpenTypingPopup(button, EPopupPolicy::PreferNative); };
		auto toggleOverlay = [this] (FButton* button) { ToggleNonBlockingPopup(button, EPopupPolicy::PreferOverlay, nonBlockingOverlay); };
		auto toggleNative = [this] (FButton* button) { ToggleNonBlockingPopup(button, EPopupPolicy::PreferNative, nonBlockingNative); };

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
					.Style("Button.Accent")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(openOverlay),

					FNew(FTextButton)
					.Text("Native")
					.Style("Button.Accent")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(openNative),

					FNew(FTextButton)
					.Text("Type in overlay")
					.Style("Button.Accent")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(typeInOverlay),

					FNew(FTextButton)
					.Text("Type in native")
					.Style("Button.Accent")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(typeInNative)
				),

				FNew(FLabel)
				.Text("Non-blocking: only its button closes it")
				.Style("Label/Text"),

				FNew(FHorizontalStack)
				.Spacing(10)
				(
					FNew(FTextButton)
					.Text("Toggle overlay")
					.Style("FButton")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(toggleOverlay),

					FNew(FTextButton)
					.Text("Toggle native")
					.Style("FButton")
					.FillRatio(1.0f)
					.Height(32)
					.OnClick(toggleNative),

					FNew(FTextButton)
					.Text("Count clicks")
					.Style("FButton")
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

				FNew(FLabel)
				.Text("At a point: right-click the empty area below")
				.Style("Label/Text"),

				FNew(FHorizontalStack)
				.Spacing(5)
				.HAlign(EHAlign::Left)
				(
					FNew(FComboBox)
					.Options({ "Small", "Medium", "Large" })
					.SelectedItemIndex(0),

					FNew(FLabeledCheckBox)
					.Text("Labeled check box"),

					FNew(FRadioGroup)
					.Direction(EStackDirection::Horizontal)
					.Spacing(5)
					.SelectedValue(0)
					.OnSelectionChanged([this] (i64 value)
					{
						SetStatus(value == 0 ? "Left" : value == 1 ? "Center" : "Right");
					})
					(
						FNew(FLabeledRadioButton).Text("Left").Value(0),
						FNew(FLabeledRadioButton).Text("Center").Value(1),
						FNew(FLabeledRadioButton).Text("Right").Value(2)
					)
				),

				FNew(FWidget)
				.FillRatio(1.0f),

				FNew(FLabel)
				.Text("Placement: overlays flip and slide to stay in the window, native popups may leave it")
				.Style("Label/Text"),

				FNew(FHorizontalStack)
				.Spacing(10)
				(
					FNew(FTextButton)
					.Text("Overlay")
					.Style("FButton")
					.Width(90)
					.Height(32)
					.OnClick(openOverlay),

					FNew(FWidget)
					.FillRatio(1.0f),

					FNew(FCheckBox),

					FNew(FTextButton)
					.Text("Native")
					.Style("FButton")
					.Width(90)
					.Height(32)
					.OnClick(openNative),

					FNew(FTextButton)
					.Text("Overlay")
					.Style("FButton")
					.Width(90)
					.Height(32)
					.OnClick(openOverlay)
				)
			)
		);
	}
};

static Ref<FTheme> CreateCustomTheme(FApplication& app);

int main(int argc, char* argv[])
{
	FApplication app(argc, argv);

	app.SetTheme<FHeliumDarkTheme>();

	app.CreateMainWindow<PopupSampleWindow>();

#if FUSION_PLATFORM_MAC
	app.SetInitialWindowSize(800, 600);
#else
	app.SetInitialWindowSize(1200, 900);
#endif

	return app.Run();
}

Ref<FTheme> CreateCustomTheme(FApplication& app)
{
	Ref<FTheme> theme = app.CreateMainTheme();

	theme->MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FPen FocusOutline = FPen::Solid(FColor(0.47f, 0.73f, 1.0f, 0.85f)).Thickness(2.0f);

			FUSION_STYLE(PopupSampleWindow, "PopupSampleWindow", Background, Padding)
			{
				Background = FColor(0.13f, 0.13f, 0.15f);
				Padding = FMargin(1, 1, 1, 1) * 15;
			}

			FUSION_STYLE(FDecoratedBox, "PopupPanel", Background, Border, Padding)
			{
				Background = FColor(0.18f, 0.18f, 0.21f);
				Border = FColor(0.38f, 0.38f, 0.43f);
				Padding = FMargin(1, 1, 1, 1) * 8;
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

			FUSION_STYLE(FButton, "Button.Accent", Background, Border)
			{
				Extends("Button/Base");
				Background = FColor(0.23f, 0.51f, 0.96f);
				Border = FColor(0.16f, 0.40f, 0.82f);

				FUSION_ON(Hovered)
				{
					Background = FColor(0.38f, 0.65f, 0.98f);
				}
				FUSION_ON(Pressed, Hovered)
				{
					Background = FColor(0.11f, 0.31f, 0.85f);
				}
			}

			FUSION_STYLE(FButton, "FButton", Background, Border)
			{
				Extends("Button/Base");
				Background = FColor(0.22f, 0.22f, 0.25f);
				Border = FColor(0.38f, 0.38f, 0.43f);

				FUSION_ON(Hovered)
				{
					Background = FColor(0.29f, 0.29f, 0.33f);
				}
				FUSION_ON(Pressed, Hovered)
				{
					Background = FColor(0.16f, 0.16f, 0.19f);
				}
			}

			FUSION_STYLE(FLabel, "Button.Accent/Label", Color)
			{
				Color = FColors::White;
			}

			FUSION_STYLE(FLabel, "FButton/Label", Color)
			{
				Color = FColors::White;
			}

			FUSION_STYLE(FTextInput, "TextInput/Base", Shape, Background, Border, Padding, Font,
				TextColor, PlaceholderColor, SelectionColor, CursorColor)
			{
				Shape = FRoundedRectangle(5.0f);
				Background = FColor(0.10f, 0.10f, 0.12f);
				Border = FColor(0.30f, 0.30f, 0.34f);
				Padding = FMargin(8, 6, 8, 6);
				Font = FFont::Regular(FFont::kDefaultFamilyName, 14);
				TextColor = FColors::White;
				PlaceholderColor = FColor(0.45f, 0.45f, 0.50f);
				SelectionColor = FColor(0.23f, 0.51f, 0.96f, 0.45f);
				CursorColor = FColors::White;

				FUSION_ON(Focused)
				{
					Border = FColor(0.47f, 0.73f, 1.0f, 0.85f);
				}
			}

			FUSION_STYLE(FCheckBox, "FCheckBox", Background, Border, CheckMarkColor, Padding)
			{
				Extends("Button/Base");

				Background = FColor(0.10f, 0.10f, 0.12f);
				Border = FColor(0.38f, 0.38f, 0.43f);
				CheckMarkColor = FColors::White;
				Padding = FMargin(1, 1, 1, 1) * 4.0f;

				FUSION_ON(Hovered)
				{
					Background = FColor(0.16f, 0.16f, 0.19f);
					Border = FColor(0.50f, 0.50f, 0.56f);
				}

				FUSION_ON(Pressed, Hovered)
				{
					Background = FColor(0.26f, 0.26f, 0.30f);
					Border = FColor(0.62f, 0.62f, 0.68f);
				}
			}

			FUSION_STYLE(FRadioButton, "FRadioButton", Background, Border, Shape, DotColor, Padding)
			{
				Extends("FCheckBox");

				Shape = FCircle();
				DotColor = FColors::White;
				Padding = FMargin(1, 1, 1, 1) * 7.0f;
			}

			FUSION_STYLE(FScrollBox, "ScrollBox/Base",
				Background, Border, Shape,
				TrackBackground, TrackShape,
				ThumbBackground, ThumbHoverBackground, ThumbPressedBackground, ThumbDisabledBackground, ThumbShape,
				ScrollbarThickness, ScrollbarPadding, ContentPadding)
			{
				Background = FColor(0.10f, 0.10f, 0.12f);
				Border = FColor(0.22f, 0.22f, 0.26f);
				Shape = FRoundedRectangle(5.0f);

				TrackBackground = FColor(0.08f, 0.08f, 0.10f);
				TrackShape = FRoundedRectangle(4.0f);

				ThumbBackground = FColor(0.28f, 0.28f, 0.33f);
				ThumbHoverBackground = FColor(0.42f, 0.42f, 0.48f);
				ThumbPressedBackground = FColor(0.58f, 0.58f, 0.65f);
				ThumbDisabledBackground = FColor(0.18f, 0.18f, 0.20f);
				ThumbShape = FRoundedRectangle(4.0f);

				ContentPadding = FMargin(1, 1, 1, 1) * 10;
				ScrollbarThickness = 15.0f;
				ScrollbarPadding = 3.0f;
			}

			FUSION_STYLE(FListBox, "FListBox", Background, Border, Shape, Padding)
			{
				Background = FColor(0.18f, 0.18f, 0.21f);
				Border = FColor(0.38f, 0.38f, 0.43f);
				Shape = FRoundedRectangle(5.0f);
				Padding = FMargin(4, 4, 4, 4);
			}

			FUSION_STYLE(FScrollBox, "FListBox/ScrollBox", ThumbBackground, ThumbShape)
			{
				ThumbBackground = FColor(0.38f, 0.38f, 0.43f);
				ThumbShape = FRoundedRectangle(4.0f);
			}

			FUSION_STYLE(FListBoxItem, "FListBox/ScrollBox/Item", Background, Shape, Padding)
			{
				Background = FColor();
				Shape = FRoundedRectangle(4.0f);
				Padding = FMargin(8, 5, 8, 5);

				FUSION_ON(Hovered)
				{
					Background = FColor(0.28f, 0.28f, 0.33f);
				}
				FUSION_ON(Selected)
				{
					Background = FColor(0.23f, 0.51f, 0.96f);
				}
			}

			FUSION_STYLE(FLabel, "FListBox/ScrollBox/Item/Label", Color)
			{
				Color = FColors::White;
			}

			FUSION_STYLE(FMenu, "FMenu", Background, Border, Shape, Padding)
			{
				Background = FColor(0.18f, 0.18f, 0.21f);
				Border = FColor(0.38f, 0.38f, 0.43f);
				Shape = FRoundedRectangle(5.0f);
				Padding = FMargin(4, 4, 4, 4);
			}

			FUSION_STYLE(FMenuItem, "FMenuItem", Background, Shape, Padding)
			{
				Background = FColor();
				Shape = FRoundedRectangle(4.0f);
				Padding = FMargin(8, 5, 12, 5);

				// Before Hovered, so that the hover color wins.
				FUSION_ON(Expanded)
				{
					Background = FColor(0.28f, 0.28f, 0.33f);
				}
				FUSION_ON(Hovered)
				{
					Background = FColor(0.23f, 0.51f, 0.96f);
				}
				FUSION_ON(Pressed, Hovered)
				{
					Background = FColor(0.16f, 0.40f, 0.82f);
				}
				FUSION_ON(Disabled)
				{
					Background = FColor();
				}
			}

			FUSION_STYLE(FLabel, "FMenuItem/Label", Color)
			{
				Color = FColors::White;

				FUSION_ON(Disabled)
				{
					Color = FColor(0.45f, 0.45f, 0.50f);
				}
			}

			FUSION_STYLE(FMenuSection, "FMenuSection", Padding)
			{
				Padding = FMargin(8, 6, 8, 6);
			}

			FUSION_STYLE(FLabel, "FMenuSection/Label", Color, Font)
			{
				Color = FColor(0.60f, 0.60f, 0.66f);
				Font = FFont::Regular(FFont::kDefaultFamilyName, 11);
			}

			FUSION_STYLE(FDecoratedBox, "FMenuSection/Line", Background)
			{
				Background = FColor(0.32f, 0.32f, 0.37f);
			}

			FUSION_STYLE(FComboBox, "FComboBox", Background, Padding, Border,
				Shape, Outline, OutlineOffset,
				TextColor, Font, TextHAlign, TextTransform)
			{
				Background = FColor(0.10f, 0.10f, 0.12f);
				Border = FColor(0.30f, 0.30f, 0.34f);
				Shape = FRoundedRectangle(5.0f);
				TextColor = FColors::White;
				Font = FFont::Regular(FFont::kDefaultFamilyName, 14);
				Padding = FMargin(5);
				TextHAlign = EHAlign::Left;
				TextTransform = FAffineTransform::Identity();

				FUSION_ON(Hovered)
				{
					Border = FColor(0.42f, 0.42f, 0.48f);
				}
				FUSION_ON(FocusVisible)
				{
					Outline = FocusOutline;
					OutlineOffset = 2.5f;
				}
				FUSION_ON(Pressed)
				{
					TextTransform = FAffineTransform::Translation(FVec2(0, 2.5f));
				}
				FUSION_ON(Disabled)
				{
					Background = FColor(0.13f, 0.13f, 0.15f);
					Border = FColor(0.22f, 0.22f, 0.26f);
					TextColor = FColor(0.45f, 0.45f, 0.50f);
				}
			}
		});

	return theme;
}
