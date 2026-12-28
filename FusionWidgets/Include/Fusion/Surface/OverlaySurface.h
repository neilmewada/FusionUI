#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion
{

	class FUSIONWIDGETS_API FOverlaySurface : public FSurface
	{
		FUSION_CLASS(FOverlaySurface, FSurface)
	protected:

		FOverlaySurface(FName name = "OverlaySurface");

		// - Lifecycle -

		bool Initialize() override;

		void SetDpiScale(f32 scale) override;

	public:

		// - Public API -

		FVec2 GetPositionInParent() override;

		void SetPositionInParent(FVec2 position) override { m_PositionInParent = position; }

		void SetSize(FVec2 size) override;

		FWindowHandle GetWindowHandle() const override;

		FVec2 WindowToSurfacePoint(FVec2 position) override;

		void RequestTextInput() override;
		void ReleaseTextInput() override;

	protected:

		FVec2 m_PositionInParent;

	};

}