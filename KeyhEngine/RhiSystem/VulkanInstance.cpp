#include "RhiSystemPch.h"
#include "VulkanInstance.h"
#include "VulkanDevice.h"

namespace keyh
{
	bool VulkanInstance::initialize()
	{
		VkApplicationInfo applicationInfo = {};
		applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		applicationInfo.pApplicationName = "KeyhEngine";
		applicationInfo.applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
		applicationInfo.pEngineName = "KeyhEngine";
		applicationInfo.engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
		applicationInfo.apiVersion = VK_API_VERSION_1_0;

		VkInstanceCreateInfo instanceCreateInfo = {};
		instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		instanceCreateInfo.pApplicationInfo = &applicationInfo;

		VkResult result = vkCreateInstance(&instanceCreateInfo, nullptr, &_instance);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan instance. VkResult: %d", result);
			return false;
		}

		uint32 physicalDeviceCount = 0;
		result = vkEnumeratePhysicalDevices(_instance, &physicalDeviceCount, nullptr);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to enumerate Vulkan physical device count. VkResult: %d", result);
			vkDestroyInstance(_instance, nullptr);
			_instance = VK_NULL_HANDLE;
			return false;
		}

		if (physicalDeviceCount == 0)
			return true;

		Vector<VkPhysicalDevice> physicalDevices;
		physicalDevices.resize(physicalDeviceCount);
		result = vkEnumeratePhysicalDevices(_instance, &physicalDeviceCount, physicalDevices.data());
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to enumerate Vulkan physical devices. VkResult: %d", result);
			vkDestroyInstance(_instance, nullptr);
			_instance = VK_NULL_HANDLE;
			return false;
		}

		for (uint32 index = 0; index < physicalDeviceCount; ++index)
		{
			IRhiDevice* device = _devices.emplace_back<VulkanDevice>(physicalDevices[index]);
			if (device->initialize() == false)
			{
				_devices.clear();
				vkDestroyInstance(_instance, nullptr);
				_instance = VK_NULL_HANDLE;
				return false;
			}
		}

		return true;
	}

	VulkanInstance::~VulkanInstance()
	{
		_devices.clear();
		if (_instance != VK_NULL_HANDLE)
			vkDestroyInstance(_instance, nullptr);
	}
}
