#include "FakeRenderer.h"

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

namespace Fusion::Tests
{
	IPtr<FRenderSnapshot> FFakeRenderer::LastFrame(FWindowHandle window) const
	{
		auto it = m_Frames.find(window.Get());
		return it != m_Frames.end() ? it->second : nullptr;
	}
}
