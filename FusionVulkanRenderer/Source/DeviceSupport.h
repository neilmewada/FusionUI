#pragma once

#include "Fusion/VulkanRenderer.h"

namespace Fusion::Vulkan
{
	struct FDeviceCandidate
	{
		VkPhysicalDeviceType Type = VK_PHYSICAL_DEVICE_TYPE_OTHER;
		bool CanShowWindow = false;
	};

	inline int ScoreDeviceType(VkPhysicalDeviceType type)
	{
		switch (type)
		{
		case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return 4;
		case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return 3;
		case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return 2;
		case VK_PHYSICAL_DEVICE_TYPE_CPU: return 0; // software rendering, the slowest
		default: return 1;
		}
	}

	//! @brief Returns the index of the best GPU that can draw to a window, or -1 if none can.
	inline int PickDevice(const TArray<FDeviceCandidate>& candidates)
	{
		int best = -1;
		int bestScore = -1;

		for (int i = 0; i < (int)candidates.Size(); i++)
		{
			const int score = ScoreDeviceType(candidates[i].Type);
			if (candidates[i].CanShowWindow && score > bestScore)
			{
				best = i;
				bestScore = score;
			}
		}
		return best;
	}

	//! @brief Returns the anisotropic filtering level to use, or 0 if the GPU doesn't support it.
	inline f32 PickAnisotropy(const VkPhysicalDeviceFeatures& features, const VkPhysicalDeviceLimits& limits)
	{
		return features.samplerAnisotropy ? FMath::Min(16.0f, limits.maxSamplerAnisotropy) : 0.0f;
	}

} // namespace Fusion::Vulkan
