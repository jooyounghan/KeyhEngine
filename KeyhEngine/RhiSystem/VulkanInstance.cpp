#include "RhiSystemPch.h"
#include "VulkanInstance.h"
#include "VulkanDevice.h"

namespace keyh
{
	VulkanInstance::~VulkanInstance()
	{
		_physicalDevices.clear();
		if (_instance != VK_NULL_HANDLE)
			vkDestroyInstance(_instance, nullptr);
	}

	bool VulkanInstance::initialize()
	{
		if (_instance != VK_NULL_HANDLE)
			return true;

		_physicalDevices.clear();

		VkApplicationInfo applicationInfo = {};
		applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		applicationInfo.pApplicationName = "KeyhEngine";
		applicationInfo.applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
		applicationInfo.pEngineName = "KeyhEngine";
		applicationInfo.engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0);
		applicationInfo.apiVersion = VK_API_VERSION_1_2;

		VkInstanceCreateInfo instanceCreateInfo = {};
		instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		instanceCreateInfo.pApplicationInfo = &applicationInfo;

		VkResult result = vkCreateInstance(&instanceCreateInfo, nullptr, &_instance);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan instance. VkResult: %d", result);
			return false;
		}

		Vector<VkPhysicalDevice> physicalDevices;
		if (enumeratePhysicalDevices(physicalDevices) == false)
		{
			KEYH_ASSERT(false, "Failed to enumerate Vulkan physical devices.");
			vkDestroyInstance(_instance, nullptr);
			_instance = VK_NULL_HANDLE;
			return false;
		}

		const uint32 physicalDeviceCount = static_cast<uint32>(physicalDevices.size());
		_physicalDevices.reserve(physicalDeviceCount);

		uint32 validPhysicalDeviceCount = 0;
		for (uint32 index = 0; index < physicalDeviceCount; ++index)
		{
			VulkanPhysicalDeviceInfo physicalDeviceInfo;
			if (initializePhysicalDevice(physicalDeviceInfo, physicalDevices[index]) == false)
				continue;

			_physicalDevices.push_back(keyh::move(physicalDeviceInfo));
		}
		_physicalDevices.shrinkToFit();

		return true;
	}

	uint32 VulkanInstance::getAdapterCount() const
	{
		return static_cast<uint32>(_physicalDevices.size());
	}

	const RhiAdapterInfo* VulkanInstance::getAdapterInfo(uint32 adapterIndex) const
	{
		if (adapterIndex >= _physicalDevices.size())
			return nullptr;
		return &_physicalDevices[adapterIndex]._adapterInfo;
	}

	Ptr<IRhiDevice> VulkanInstance::createDevice(uint32 adapterIndex)
	{
		if (adapterIndex >= _physicalDevices.size())
		{
			KEYH_ASSERT(false, "Vulkan adapter index must refer to an enumerated physical device. Initialize the instance first.");
			return {};
		}

		const VulkanPhysicalDeviceInfo& physicalDeviceInfo = _physicalDevices[adapterIndex];
		Ptr<IRhiDevice> device = makePtr<IRhiDevice, VulkanDevice>(&physicalDeviceInfo);
		if (device->initialize() == false)
			return {};
		return device;
	}

	bool VulkanInstance::enumeratePhysicalDevices(Vector<VkPhysicalDevice>& physicalDevices)
	{
		if (_instance == VK_NULL_HANDLE)
		{
			KEYH_ASSERT(false, "Vulkan instance must be valid before enumerating physical devices.");
			return false;
		}

		physicalDevices.clear();

		uint32 physicalDeviceCount = 0;
		VkResult result = vkEnumeratePhysicalDevices(_instance, &physicalDeviceCount, nullptr);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to enumerate Vulkan physical device count. VkResult: %d", result);
			return false;
		}
		if (physicalDeviceCount == 0)
			return true;
		physicalDevices.resize(physicalDeviceCount);
		result = vkEnumeratePhysicalDevices(_instance, &physicalDeviceCount, physicalDevices.data());
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to enumerate Vulkan physical devices. VkResult: %d", result);
			return false;
		}
		return true;
	}

	bool VulkanInstance::initializePhysicalDevice(VulkanPhysicalDeviceInfo& physicalDeviceInfo, VkPhysicalDevice physicalDevice)
	{
		if (physicalDevice == VK_NULL_HANDLE)
		{
			KEYH_ASSERT(false, "Vulkan physical device must be valid before initialization.");
			return false;
		}

		physicalDeviceInfo._physicalDevice = physicalDevice;
		VkPhysicalDeviceProperties properties = {};
		vkGetPhysicalDeviceProperties(physicalDevice, &properties);
		physicalDeviceInfo._adapterInfo.description = StaticStringW::toWideString(properties.deviceName);
		physicalDeviceInfo._adapterInfo.vendorId = properties.vendorID;
		physicalDeviceInfo._adapterInfo.deviceId = properties.deviceID;
		physicalDeviceInfo._adapterInfo.isSoftware = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;

		VkPhysicalDeviceMemoryProperties memoryProperties = {};
		vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);
		for (uint32 index = 0; index < memoryProperties.memoryHeapCount; ++index)
		{
			const VkMemoryHeap& memoryHeap = memoryProperties.memoryHeaps[index];
			if ((memoryHeap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0)
				physicalDeviceInfo._adapterInfo.dedicatedVideoMemory += static_cast<size_t>(memoryHeap.size);
			else
				physicalDeviceInfo._adapterInfo.sharedSystemMemory += static_cast<size_t>(memoryHeap.size);
		}

		uint32 queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
		if (queueFamilyCount == 0)
		{
			KEYH_ASSERT(false, "Vulkan physical device must expose at least one queue family.");
			return false;
		}

		physicalDeviceInfo._queueFamilies.resize(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, physicalDeviceInfo._queueFamilies.data());
		return selectQueueFamilies(physicalDeviceInfo);
	}

	bool VulkanInstance::selectQueueFamilies(VulkanPhysicalDeviceInfo& physicalDeviceInfo)
	{
		for (uint32 queueTypeIndex = 0; queueTypeIndex < kCommandQueueTypeCount; ++queueTypeIndex)
			physicalDeviceInfo._queueFamilyIndices[queueTypeIndex] = kInvalidUint32;

		StaticArray<VkQueueFlags, kCommandQueueTypeCount> requiredFlags;
		requiredFlags[static_cast<uint32>(ECommandQueueType::Direct)] = VK_QUEUE_GRAPHICS_BIT;
		requiredFlags[static_cast<uint32>(ECommandQueueType::Compute)] = VK_QUEUE_COMPUTE_BIT;
		requiredFlags[static_cast<uint32>(ECommandQueueType::Copy)] = VK_QUEUE_TRANSFER_BIT;

		for (uint32 queueTypeIndex = 0; queueTypeIndex < kCommandQueueTypeCount; ++queueTypeIndex)
		{
			for (uint32 familyIndex = 0; familyIndex < physicalDeviceInfo._queueFamilies.size(); ++familyIndex)
			{
				const VkQueueFamilyProperties& queueFamily = physicalDeviceInfo._queueFamilies[familyIndex];
				if (queueFamily.queueCount == 0 || (queueFamily.queueFlags & requiredFlags[queueTypeIndex]) != requiredFlags[queueTypeIndex])
					continue;

				bool isTargetFamily = false;
				// select a queue family that only supports the requested queue type, if possible
				if (queueTypeIndex == static_cast<uint32>(ECommandQueueType::Compute))
					isTargetFamily = (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0;
				else if (queueTypeIndex == static_cast<uint32>(ECommandQueueType::Copy))
					isTargetFamily = (queueFamily.queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) == 0;

				// if this is the first valid queue family for this queue type, or if this is a target family, select it
				if (physicalDeviceInfo._queueFamilyIndices[queueTypeIndex] == kInvalidUint32 || isTargetFamily)
					physicalDeviceInfo._queueFamilyIndices[queueTypeIndex] = familyIndex;
				
				// if this is a target family or a direct queue type, break the loop
				if (isTargetFamily || queueTypeIndex == static_cast<uint32>(ECommandQueueType::Direct))
					break;
			}
		}

		constexpr uint32 directIndex = static_cast<uint32>(ECommandQueueType::Direct);
		constexpr uint32 computeIndex = static_cast<uint32>(ECommandQueueType::Compute);
		constexpr uint32 copyIndex = static_cast<uint32>(ECommandQueueType::Copy);

		if (physicalDeviceInfo._queueFamilyIndices[directIndex] == kInvalidUint32)
		{
			KEYH_ASSERT(false, "Vulkan physical device must expose at least one queue family that supports graphics operations.");
			return false;
		}

		// if the physical device does not expose a compute or copy queue family, use the direct queue family instead
		const uint32 directQueueFamilyIndex = physicalDeviceInfo._queueFamilyIndices[directIndex];
		if (physicalDeviceInfo._queueFamilyIndices[computeIndex] == kInvalidUint32)
			physicalDeviceInfo._queueFamilyIndices[computeIndex] = directQueueFamilyIndex;
		
		if (physicalDeviceInfo._queueFamilyIndices[copyIndex] == kInvalidUint32)
			physicalDeviceInfo._queueFamilyIndices[copyIndex] = directQueueFamilyIndex;

		return true;
	}
}
