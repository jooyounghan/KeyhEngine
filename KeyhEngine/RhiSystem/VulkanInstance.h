#pragma once
#include "IRhiInstance.h"

namespace keyh
{
	struct VulkanPhysicalDeviceInfo
	{
		VkPhysicalDevice							_physicalDevice = VK_NULL_HANDLE;
		RhiAdapterInfo								_adapterInfo;
		Vector<VkQueueFamilyProperties>				_queueFamilies;
		StaticArray<uint32, kCommandQueueTypeCount> _queueFamilyIndices = {};
	};

	class VulkanInstance : public IRhiInstance
	{
	public:
		VulkanInstance() = default;
		virtual ~VulkanInstance() override;

	public:
		virtual bool initialize() override;

	public:
		virtual uint32					getAdapterCount() const override;
		virtual const RhiAdapterInfo*	getAdapterInfo(uint32 adapterIndex) const override;
	
	public:
		virtual Ptr<IRhiDevice> createDevice(uint32 adapterIndex) override;

	public:
		inline VkInstance getNativeInstance() const { return _instance; }

	private:
		bool enumeratePhysicalDevices(Vector<VkPhysicalDevice>& physicalDevices);

	private:
		bool initializePhysicalDevice(VulkanPhysicalDeviceInfo& physicalDeviceInfo, VkPhysicalDevice physicalDevice);
		bool selectQueueFamilies(VulkanPhysicalDeviceInfo& physicalDeviceInfo);

	private:
		VkInstance							_instance = VK_NULL_HANDLE;
		Vector<VulkanPhysicalDeviceInfo>	_physicalDevices;
	};
}
