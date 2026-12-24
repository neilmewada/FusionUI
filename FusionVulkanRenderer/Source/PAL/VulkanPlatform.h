#pragma once

#ifndef FUSION_VULKAN_VALIDATION
#   if _DEBUG
#       define FUSION_VULKAN_VALIDATION 1
#   else
#       define FUSION_VULKAN_VALIDATION 0
#   endif
#endif

// Reports GPU work that is missing a wait. Define as 0 to turn off only this check.
#ifndef FUSION_VULKAN_SYNC_VALIDATION
#   define FUSION_VULKAN_SYNC_VALIDATION FUSION_VULKAN_VALIDATION
#endif

namespace Fusion::Vulkan
{
    struct FVulkanTempSurfaceBase
    {
		VkSurfaceKHR tempSurface = VK_NULL_HANDLE;
    };

    class FVulkanPlatformBase
    {
    public:

        FVulkanPlatformBase() = delete;
		~FVulkanPlatformBase() = delete;

		

    };
    
} // namespace Fusion

#if FUSION_PLATFORM_WINDOWS
#include "Windows/VulkanWindowsPlatform.h"
#undef max
#elif FUSION_PLATFORM_MAC
#include "Mac/VulkanMacPlatform.h"
#elif FUSION_PLATFORM_LINUX
#include "Linux/VulkanLinuxPlatform.h"
#endif
