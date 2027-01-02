#pragma once

#include <Fusion/Core.h>
#include <Fusion/Widgets.h>

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

using namespace Fusion;

//! @brief Base of every drawing in this sample: colors from the theme, and helpers to lay out examples side by side.
class PaintDemo : public FWidget
{
	FUSION_WIDGET(PaintDemo, FWidget)
public:

	PaintDemo()
	{
		// Styles are found by exact class name, so the derived demos have to ask for this one.
		Style("PaintDemo");
	}

	FUSION_STYLE_PROPERTIES(
		(FColor, TextColor, Paint),
		(FColor, LineColor, Paint),
		(FColor, FillColor, Paint)
	);

protected:

	static constexpr f32 kCaptionHeight = 18.0f;

	//! @brief One of several equally wide cells, without the caption under it.
	FRect GetCell(int index, int count) const
	{
		const FVec2 size = GetLayoutSize();
		const f32 width = size.x / (f32)count;

		return FRect::FromSize((f32)index * width, 0, width, size.y - kCaptionHeight);
	}

	static FRect CenterInCell(const FRect& cell, FVec2 size)
	{
		return FRect::FromSize(cell.GetCenter() - size * 0.5f, size);
	}

	void DrawCaption(FPainter& painter, const FRect& cell, const FString& text) const
	{
		painter.SetFont(FFont::Regular(FFont::kDefaultFamilyName, 11));
		painter.SetPen(TextColor());
		painter.DrawText(FRect(cell.left, cell.bottom, cell.right, cell.bottom + kCaptionHeight), text,
			ETextWrap::None, EHAlign::Center, EVAlign::Center);
	}
};

//! @brief A drawing that plays while the mouse is over it, or all the time.
class AnimatedPaintDemo : public PaintDemo
{
	FUSION_WIDGET(AnimatedPaintDemo, PaintDemo)
public:

	AnimatedPaintDemo()
	{
		m_Phase = 0.0f;
		m_Duration = 4.0f;
		m_AlwaysPlays = false;
	}

	//! @brief Goes from 0 to 1, then starts over.
	FUSION_PROPERTY(f32, Phase);

	FUSION_PROPERTY(f32, Duration);
	FUSION_PROPERTY(bool, AlwaysPlays);

	// Animations need the application, which a widget only has once it is in a window.
	void SetParentSurfaceRecursive(Ref<FSurface> surface) override
	{
		Super::SetParentSurfaceRecursive(surface);

		if (surface && AlwaysPlays())
			Play();
	}

	void OnMouseEnter(FMouseEvent& event) override
	{
		Super::OnMouseEnter(event);

		if (!AlwaysPlays())
			Play();
	}

	void OnMouseLeave(FMouseEvent& event) override
	{
		Super::OnMouseLeave(event);

		if (!AlwaysPlays() && animation)
			animation->Pause();
	}

protected:

	//! @brief Goes smoothly from 0 to 1 and back once per loop. `shift` moves where in that it starts.
	f32 GetWave(f32 shift = 0.0f) const
	{
		return 0.5f - 0.5f * FMath::Cos((Phase() + shift) * FMath::PI * 2.0f);
	}

private:

	void Play()
	{
		if (animation)
		{
			animation->Resume();
			return;
		}

		animation = FAnimate_Tween(this, Phase)
			.Duration(Duration())
			.Loop(EAnimationLoopMode::Loop)
			.Easing(EEasingType::Linear)
			.From(0.0f)
			.To(1.0f)
			.Play();
	}

	Ref<FAnimation> animation;
};
