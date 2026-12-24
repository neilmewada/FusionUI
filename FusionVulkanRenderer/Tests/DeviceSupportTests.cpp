#include <gtest/gtest.h>

#include "DeviceSupport.h"

namespace Fusion::Vulkan::Tests
{
	constexpr VkPhysicalDeviceType Dedicated = VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
	constexpr VkPhysicalDeviceType BuiltIn = VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
	constexpr VkPhysicalDeviceType Virtual = VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU;
	constexpr VkPhysicalDeviceType Other = VK_PHYSICAL_DEVICE_TYPE_OTHER;
	constexpr VkPhysicalDeviceType Software = VK_PHYSICAL_DEVICE_TYPE_CPU;

	TEST(PickDevice, PrefersTheFastestType)
	{
		const VkPhysicalDeviceType fastestFirst[] = { Dedicated, BuiltIn, Virtual, Other, Software };
		for (int fast = 0; fast < 5; fast++)
			for (int slow = fast + 1; slow < 5; slow++)
			{
				EXPECT_EQ(PickDevice({ { fastestFirst[fast], true }, { fastestFirst[slow], true } }), 0) << fast << " and " << slow;
				EXPECT_EQ(PickDevice({ { fastestFirst[slow], true }, { fastestFirst[fast], true } }), 1) << slow << " and " << fast;
			}
	}

	TEST(PickDevice, SkipsAGpuThatCantShowAWindow)
	{
		EXPECT_EQ(PickDevice({ { Dedicated, false }, { BuiltIn, true } }), 1);
	}

	TEST(PickDevice, TakesTheFirstOfTwoEqualGpus)
	{
		EXPECT_EQ(PickDevice({ { BuiltIn, true }, { BuiltIn, true } }), 0);
	}

	TEST(PickDevice, UsesASoftwareGpuIfItIsTheOnlyOne)
	{
		EXPECT_EQ(PickDevice({ { Software, true } }), 0);
	}

	TEST(PickDevice, FindsNothingWhenNoGpuWorks)
	{
		EXPECT_EQ(PickDevice({}), -1);
		EXPECT_EQ(PickDevice({ { Dedicated, false } }), -1);
	}

	TEST(PickAnisotropy, IsOffWhenUnsupported)
	{
		VkPhysicalDeviceLimits limits{};
		limits.maxSamplerAnisotropy = 1;
		EXPECT_EQ(PickAnisotropy(VkPhysicalDeviceFeatures{}, limits), 0);
	}

	TEST(PickAnisotropy, StaysWithinTheGpusLimit)
	{
		VkPhysicalDeviceFeatures features{};
		features.samplerAnisotropy = VK_TRUE;
		VkPhysicalDeviceLimits limits{};

		limits.maxSamplerAnisotropy = 8;
		EXPECT_EQ(PickAnisotropy(features, limits), 8);
		limits.maxSamplerAnisotropy = 64;
		EXPECT_EQ(PickAnisotropy(features, limits), 16);
	}
}
