#include "Support/Compare.h"
#include "Support/TestBox.h"
#include "Support/WidgetTest.h"

namespace Fusion::Tests
{
	//! @brief A stack of three buttons, 200 x 40 each, that count their clicks.
	class ButtonTest : public FWidgetTest
	{
	protected:

		Ref<FTextButton> buttons[3];
		int clicks[3] = {};

		void SetUp() override
		{
			FWidgetTest::SetUp();

			Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
			stack->ContentHAlign(EHAlign::Left);
			for (int i = 0; i < 3; i++)
			{
				buttons[i] = NewObject<FTextButton>(nullptr);
				buttons[i]->Text("Button");
				buttons[i]->Width(200);
				buttons[i]->Height(40);
				buttons[i]->OnClick([this, i] { clicks[i]++; });
				stack->AddChildWidget(buttons[i]);
			}
			Show(stack);
		}

		FWidget* Focused() const { return GetSurface()->GetFocusedWidget().Get(); }
	};

	TEST_F(ButtonTest, ClickOnAndBeside)
	{
		Click(CenterOf(*buttons[0]));
		EXPECT_EQ(clicks[0], 1);

		Click({ 500, 20 });
		EXPECT_EQ(clicks[0], 1);
		EXPECT_EQ(clicks[1], 0);
	}

	TEST_F(ButtonTest, ReleasedOutside)
	{
		MoveMouse(CenterOf(*buttons[0]));
		HoldMouse();
		MoveMouse({ 500, 300 });
		ReleaseMouse();

		EXPECT_EQ(clicks[0], 0);
	}

	TEST_F(ButtonTest, Disabled)
	{
		buttons[0]->Enabled(false);
		Tick();

		Click(CenterOf(*buttons[0]));

		EXPECT_EQ(clicks[0], 0);
	}

	TEST_F(ButtonTest, TabMovesFocus)
	{
		Click(CenterOf(*buttons[0]));
		EXPECT_EQ(Focused(), buttons[0].Get());

		PressKey(EKeyCode::Tab);
		EXPECT_EQ(Focused(), buttons[1].Get());

		PressKey(EKeyCode::Tab, EKeyModifier::LShift);
		EXPECT_EQ(Focused(), buttons[0].Get());
	}

	TEST_F(ButtonTest, SpacePressesTheFocusedButton)
	{
		Click(CenterOf(*buttons[0]));
		PressKey(EKeyCode::Tab);
		PressKey(EKeyCode::Space);

		EXPECT_EQ(clicks[0], 1);
		EXPECT_EQ(clicks[1], 1);
		EXPECT_EQ(clicks[2], 0);
	}

	TEST_F(FWidgetTest, TypingInATextInput)
	{
		Ref<FTextInput> input = NewObject<FTextInput>(nullptr);
		input->Width(300);
		input->Height(40);
		Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
		stack->AddChildWidget(input);
		Show(stack);

		Click(CenterOf(*input));
		TypeText("abc");
		EXPECT_STREQ(input->Text().CStr(), "abc");

		PressKey(EKeyCode::Backspace);
		EXPECT_STREQ(input->Text().CStr(), "ab");
	}

	//! @brief A 200 x 100 scroll box below a 200 x 50 header, showing 400 units of content.
	class ScrollTest : public FWidgetTest
	{
	protected:

		Ref<TestBox> header = MakeBox("header", 0, 0, 200, 50);
		Ref<TestBox> content = MakeBox("content", 0, 0, 100, 400);
		Ref<FScrollBox> scroll;

		void SetUp() override
		{
			FWidgetTest::SetUp();

			scroll = NewObject<FScrollBox>(nullptr);
			scroll->Width(200);
			scroll->Height(100);
			scroll->CanScrollVertical(true);
			scroll->Child(*content);

			Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
			stack->ContentHAlign(EHAlign::Left);
			stack->AddChildWidget(header);
			stack->AddChildWidget(scroll);
			Show(stack);
		}
	};

	TEST_F(ScrollTest, WheelScrolls)
	{
		MoveMouse({ 50, 100 });
		Scroll({ 0, -1 });

		EXPECT_EQ(scroll->ScrollOffset().y, 40);
	}

	TEST_F(ScrollTest, ScrolledContentIsClipped)
	{
		scroll->ScrollOffset(FVec2(0, 60));
		Tick();

		EXPECT_EQ(WidgetAt({ 50, 45 }), header.Get());
		EXPECT_TRUE(SameColor(ColorAt({ 50, 45 }), header->Color));
		EXPECT_EQ(WidgetAt({ 50, 55 }), content.Get());
		EXPECT_TRUE(SameColor(ColorAt({ 50, 55 }), content->Color));
		EXPECT_NE(WidgetAt({ 50, 155 }), content.Get());
	}

	TEST(WidgetTest, RealWidgetsAreConsistent)
	{
		auto build = []() -> Ref<FWidget>
		{
			Ref<FLabel> label = NewObject<FLabel>(nullptr);
			label->Name("label");
			label->Text("A label");

			Ref<FTextButton> button = NewObject<FTextButton>(nullptr);
			button->Name("button");
			button->Text("A button");
			button->Background(FColor(0.2f, 0.4f, 0.8f));
			button->Shape(FRoundedRectangle(6));
			button->Padding(FMargin(10, 5, 10, 5));

			Ref<FTextInput> input = NewObject<FTextInput>(nullptr);
			input->Name("input");
			input->Text("Some text");
			input->Width(300);
			input->Height(40);

			Ref<FVerticalStack> lines = NewObject<FVerticalStack>(nullptr);
			for (int i = 0; i < 12; i++)
			{
				Ref<FLabel> line = NewObject<FLabel>(nullptr);
				line->Text("A line in the scroll box");
				lines->AddChildWidget(line);
			}

			Ref<FScrollBox> scroll = NewObject<FScrollBox>(nullptr);
			scroll->Name("scroll");
			scroll->Width(300);
			scroll->Height(100);
			scroll->CanScrollVertical(true);
			scroll->Child(*lines);

			Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
			stack->Spacing(10);
			stack->AddChildWidget(label);
			stack->AddChildWidget(button);
			stack->AddChildWidget(input);
			stack->AddChildWidget(scroll);
			return stack;
		};

		CheckConsistent(build, {
			[](Scene& s) { s.Get<FLabel>("label").Text("A label with much longer text"); },
			[](Scene& s) { s["button"].Excluded(true); },
			[](Scene& s) { s["button"].Excluded(false); },
			[](Scene& s) { s.Get<FScrollBox>("scroll").ScrollOffset(FVec2(0, 35)); },
		});
	}

	class MinimumWindowSizeTest : public FWidgetTest
	{
	protected:

		Ref<FDecoratedBox> box = NewObject<FDecoratedBox>(nullptr);

		void SetUp() override
		{
			FWidgetTest::SetUp();
			box->MinWidth(300);
			box->MinHeight(200);
		}
	};

	TEST_F(MinimumWindowSizeTest, IsTheRootWidgets)
	{
		Show(box);

		EXPECT_EQ(MinimumWindowSize(), FVec2i(300, 200));
	}

	TEST_F(MinimumWindowSizeTest, IncludesPaddingAndMargin)
	{
		box->Padding(FMargin(1, 2, 3, 4));
		box->Margin(FMargin(10, 20, 30, 40));
		Show(box);

		EXPECT_EQ(MinimumWindowSize(), FVec2i(344, 266));
	}

	TEST_F(MinimumWindowSizeTest, FollowsChanges)
	{
		Show(box);

		box->MinWidth(500);
		box->Padding(FMargin(5, 5, 5, 5));
		Tick();
		EXPECT_EQ(MinimumWindowSize(), FVec2i(510, 210));

		box->MinWidth(0);
		box->MinHeight(0);
		box->Padding(FMargin());
		Tick();
		EXPECT_EQ(MinimumWindowSize(), FVec2i(0, 0));
	}

	TEST_F(MinimumWindowSizeTest, IsInTheUnitsOfTheOS)
	{
		Show(box, { 800, 600 }, 2.0f);
		EXPECT_EQ(MinimumWindowSize(), FVec2i(300, 200));

		GetPlatform().UsesPixels = true;
		Tick();
		EXPECT_EQ(MinimumWindowSize(), FVec2i(600, 400));

		ChangeScale(1.5f, { 800, 600 });
		Tick();
		EXPECT_EQ(MinimumWindowSize(), FVec2i(450, 300));
	}

	// Otherwise a long text could keep the user from making the window smaller.
	TEST_F(MinimumWindowSizeTest, IgnoresTheContent)
	{
		Ref<FDecoratedBox> child = NewObject<FDecoratedBox>(nullptr);
		child->MinWidth(700);
		box->Child(*child);
		Show(box);

		EXPECT_EQ(MinimumWindowSize(), FVec2i(300, 200));
	}
}
