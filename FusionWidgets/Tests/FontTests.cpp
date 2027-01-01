// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Support/WidgetTest.h"

using namespace Fusion;
using namespace Fusion::Tests;

TEST(FontTests, BoldUsesTheBoldFont)
{
	FTestApp app;
	Ref<FFontAtlas> atlas = app.App->GetFontAtlas();
	const int warnings = FTestApp::WarningCount();

	const FGlyph regular = atlas->FindOrAddGlyph(FFont::Regular(FFont::kDefaultFamilyName, 12), 'l');
	const FGlyph bold    = atlas->FindOrAddGlyph(FFont::Bold(FFont::kDefaultFamilyName, 12), 'l');

	EXPECT_TRUE(bold.IsValid());
	EXPECT_GT(bold.Width, regular.Width);
	EXPECT_EQ(FTestApp::WarningCount(), warnings);
}

TEST(FontTests, MissingLightWeightUsesTheRegularFont)
{
	FTestApp app;
	Ref<FFontAtlas> atlas = app.App->GetFontAtlas();

	const FFont regular = FFont::Regular(FFont::kDefaultFamilyName, 12);
	const FFont missing = FFont::Light(FFont::kDefaultFamilyName, 12);

	EXPECT_TRUE(atlas->FindOrAddGlyph(missing, 'A').IsValid());
	EXPECT_EQ(atlas->FindOrAddGlyph(missing, 'A').Advance, atlas->FindOrAddGlyph(regular, 'A').Advance);
	EXPECT_GT(atlas->GetScaledMetrics(missing).LineHeight, 0.0f);
}

TEST(FontTests, MissingHeavyWeightUsesTheBoldFont)
{
	FTestApp app;
	Ref<FFontAtlas> atlas = app.App->GetFontAtlas();

	const FGlyph bold = atlas->FindOrAddGlyph(FFont::Bold(FFont::kDefaultFamilyName, 12), 'l');

	for (EFontWeight weight : { EFontWeight::SemiBold, EFontWeight::ExtraBold, EFontWeight::Black })
	{
		const FGlyph glyph = atlas->FindOrAddGlyph(FFont(FFont::kDefaultFamilyName, 12, weight), 'l');

		EXPECT_TRUE(glyph.IsValid());
		EXPECT_EQ(glyph.Width, bold.Width);
	}
}

TEST(FontTests, MissingFamilyUsesTheDefaultFont)
{
	FTestApp app;
	Ref<FFontAtlas> atlas = app.App->GetFontAtlas();

	const FFont missing = FFont::Regular("NoSuchFont", 12);

	EXPECT_TRUE(atlas->FindOrAddGlyph(missing, 'A').IsValid());
	EXPECT_GT(atlas->GetScaledMetrics(missing).LineHeight, 0.0f);
}

TEST(FontTests, MissingFontWarnsOnce)
{
	FTestApp app;
	Ref<FFontAtlas> atlas = app.App->GetFontAtlas();
	const int warnings = FTestApp::WarningCount();

	atlas->GetScaledMetrics(FFont::Regular(FFont::kDefaultFamilyName, 12));
	EXPECT_EQ(FTestApp::WarningCount(), warnings);

	atlas->GetScaledMetrics(FFont::Regular("NoSuchFont", 12));
	atlas->FindOrAddGlyph(FFont::Regular("NoSuchFont", 20), 'A');
	EXPECT_EQ(FTestApp::WarningCount(), warnings + 1);
}
