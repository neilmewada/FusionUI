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
				.OnClick([this, policy] (FButton* nestedButton)
				{
					OpenPanel(nestedButton, policy);
				}),

				FNew(FTextButton)
				.Text("Close")
				.Style("FButton")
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
		.Policy(policy)
		.AcceptsKeyboard(true)
		.Width(240) // A text input takes all the width it can get.
		.Child(
			FNew(FTextInput)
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
		.Policy(policy)
		.BlocksBackground(false)
		.Child(
			FNew(FVerticalStack)
			.ContentHAlign(EHAlign::Fill)
			.Spacing(6)
			(
				FNew(FLabel)
				.Text("The window still works. Click the button again to close."),

				// Only possible from a non-blocking popup: popups inside a blocking one always open as its type.
				FNew(FTextButton)
				.Text("Open native from here")
				.Style("Button.Accent")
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
				.Placeholder("Type here, then open a popup: this keeps the focus"),

				FNew(FLabel)
				.Text("Blocking: click outside or press Escape to close"),

				FNew(FHorizontalStack)
				.Spacing(10)
				(
					FNew(FTextButton)
					.Text("Overlay")
					.Style("Button.Accent")
					.FillRatio(1.0f)
					.OnClick(openOverlay),

					FNew(FTextButton)
					.Text("Native")
					.Style("Button.Accent")
					.FillRatio(1.0f)
					.OnClick(openNative),

					FNew(FTextButton)
					.Text("Type in overlay")
					.Style("Button.Accent")
					.FillRatio(1.0f)
					.OnClick(typeInOverlay),

					FNew(FTextButton)
					.Text("Type in native")
					.Style("Button.Accent")
					.FillRatio(1.0f)
					.OnClick(typeInNative)
				),

				FNew(FLabel)
				.Text("Non-blocking: only its button closes it"),

				FNew(FHorizontalStack)
				.Spacing(10)
				(
					FNew(FTextButton)
					.Text("Toggle overlay")
					.Style("FButton")
					.FillRatio(1.0f)
					.OnClick(toggleOverlay),

					FNew(FTextButton)
					.Text("Toggle native")
					.Style("FButton")
					.FillRatio(1.0f)
					.OnClick(toggleNative),

					FNew(FTextButton)
					.Text("Count clicks")
					.Style("FButton")
					.FillRatio(1.0f)
					.OnClick([this]
					{
						clicks++;
						SetStatus(FString::Format("Clicks: {}", clicks));
					})
				),

				FNew(FLabel)
				.Assign(status)
				.Text("Ready"),

				FNew(FLabel)
				.Text("At a point: right-click the empty area below"),

				FNew(FHorizontalStack)
				.Spacing(16)
				.HAlign(EHAlign::Left)
				(
					FNew(FComboBox)
					.Options({ "Small", "Medium", "Large" })
					.SelectedItemIndex(0),

					FNew(FLabeledCheckBox)
					.Text("Labeled check box"),

					FNew(FRadioGroup)
					.Direction(EStackDirection::Horizontal)
					.Spacing(16)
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
				.Text("Placement: overlays flip and slide to stay in the window, native popups may leave it"),

				FNew(FHorizontalStack)
				.Spacing(10)
				(
					FNew(FTextButton)
					.Text("Overlay")
					.Style("FButton")
					.Width(90)
					.OnClick(openOverlay),

					FNew(FWidget)
					.FillRatio(1.0f),

					FNew(FCheckBox),

					FNew(FTextButton)
					.Text("Native")
					.Style("FButton")
					.Width(90)
					.OnClick(openNative),

					FNew(FTextButton)
					.Text("Overlay")
					.Style("FButton")
					.Width(90)
					.OnClick(openOverlay)
				)
			)
		);
	}
};

// The window has no panels, so it gets their color itself.
class PopupSampleTheme : public FHeliumDarkTheme
{
	FUSION_CLASS(PopupSampleTheme, FHeliumDarkTheme)
public:

	void InitStyles() override
	{
		Super::InitStyles();

		MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(PopupSampleWindow, "PopupSampleWindow", Background, Padding)
			{
				Background = theme->Get(PanelColor);
				Padding    = FMargin(15, 15, 15, 15);
			}
		});
	}
};

int main(int argc, char* argv[])
{
	FApplication app(argc, argv);

	app.SetTheme<PopupSampleTheme>();

	app.CreateMainWindow<PopupSampleWindow>();

#if FUSION_PLATFORM_MAC
	app.SetInitialWindowSize(800, 600);
#else
	app.SetInitialWindowSize(1200, 900);
#endif

	return app.Run();
}
