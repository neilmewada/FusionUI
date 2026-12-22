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

	public:

		FVec2 GetPositionInParent() override;

		void SetPositionInParent(FVec2 position) { m_PositionInParent = position; }

		void SetSize(FVec2 size);

		FWindowHandle GetWindowHandle() const override;

		FVec2 WindowToSurfacePoint(FVec2 position) override;

		void RequestTextInput() override;
		void ReleaseTextInput() override;

		// - Lifecycle -

		void Initialize() override;

	protected:

		FVec2 m_PositionInParent;

	};

}