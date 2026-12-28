#include "Support/WidgetTest.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	TEST_F(FWidgetTest, ExtendsCopiesTheFont)
	{
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(FLabel, "Base", Font)
			{
				Font = FFont::Bold("Roboto", 30);
			}
			FUSION_STYLE(FLabel, "Derived", Color)
			{
				Extends("Base");
				Color = FColors::White;
			}
		});

		FFont font;
		ASSERT_TRUE(theme->FindStyle("Derived")->TryGet("Font", font, EStyleState::Default));
		EXPECT_EQ(font, FFont::Bold("Roboto", 30));
	}

	TEST_F(FWidgetTest, ExtendingAMissingStyleWarns)
	{
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->MergeStyleSheet(FUSION_STYLE_SHEET
		{
			FUSION_STYLE(FLabel, "Derived", Color)
			{
				Extends("Missing");
				Color = FColors::White;
			}
		});

		EXPECT_EQ(FTestApp::WarningCount(), 1);
	}

	//! @brief Warnings logged by two widgets that both use this style name. Empty means no style name.
	static int WarningsFromTwoLabels(const char* styleName)
	{
		FTestApp app;
		Ref<FTheme> theme = NewObject<FTheme>(nullptr);
		theme->Style("Known");
		app.App->SetRootTheme(theme);

		Ref<FLabel> first = NewObject<FLabel>(nullptr);
		Ref<FLabel> second = NewObject<FLabel>(nullptr);
		if (*styleName)
		{
			first->Style(styleName);
			second->Style(styleName);
		}

		Ref<FVerticalStack> stack = NewObject<FVerticalStack>(nullptr);
		(*stack)(*first, *second);

		FTestApp::ResetErrors();
		app.Open(stack);
		app.Tick();
		return FTestApp::WarningCount();
	}

	TEST_F(FWidgetTest, MissingStyleWarnsOncePerName)
	{
		EXPECT_EQ(WarningsFromTwoLabels("Mising"), 1);
	}

	TEST_F(FWidgetTest, KnownOrUnnamedStyleDoesNotWarn)
	{
		EXPECT_EQ(WarningsFromTwoLabels("Known"), 0);
		EXPECT_EQ(WarningsFromTwoLabels(""), 0);
	}
}
