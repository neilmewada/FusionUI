#pragma once

// Copyright (c) 2026 Neil Mewada
// SPDX-License-Identifier: MIT

#include "Fusion/Widgets.h"

#include <map>

namespace Fusion::Tests
{
	//! @brief A renderer that draws nothing and keeps each window's last frame.
	class FFakeRenderer : public IFRenderBackend
	{
	public:

		explicit FFakeRenderer(IFPlatformBackend* platform) : IFRenderBackend(platform) {}

		//! @brief Null if the window hasn't drawn yet.
		IPtr<FRenderSnapshot> LastFrame(FWindowHandle window) const;

		//! @brief How many frames were sent, for all windows together.
		int FrameCount = 0;

		// - IFRenderBackend -

		FRenderBackendCapabilities GetRenderCapabilities() override { return {}; }
		bool IsInitialized(FInstanceHandle) override { return true; }
		bool InitializeInstance(FInstanceHandle) override { return true; }
		void ShutdownInstance(FInstanceHandle) override { m_Frames.clear(); }

		FAtlasHandle CreateLayeredAtlas(bool, u32, u32) override { return FAtlasHandle(m_NextAtlas++); }
		void UploadAtlasRegionAsync(FAtlasHandle, u32, FVec2i, FVec2i, const u8*, int) override {}
		void GrowLayeredAtlas(FAtlasHandle, u32) override {}
		void SetFontAtlas(FInstanceHandle, FAtlasHandle) override {}
		void SetImageAtlas(FInstanceHandle, FAtlasHandle) override {}
		void DestroyAtlas(FAtlasHandle) override {}

		// Each target uses its window's number, so a frame can be found by window.
		FRenderTargetHandle AcquireWindowRenderTarget(FInstanceHandle, FWindowHandle window) override { return FRenderTargetHandle(window.Get()); }
		void ReleaseRenderTarget(FInstanceHandle, FRenderTargetHandle target) override { m_Frames.erase(target.Get()); }
		bool RenderTick() override { return true; }
		void SubmitSnapshot(FRenderTargetHandle target, IPtr<FRenderSnapshot> snapshot) override { m_Frames[target.Get()] = snapshot; FrameCount++; }

	private:

		u32 m_NextAtlas = 0;
		std::map<u32, IPtr<FRenderSnapshot>> m_Frames;
	};
}
