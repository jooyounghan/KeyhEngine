#pragma once
#include "IRhiInstance.h"

namespace keyh
{
	class VulkanInstance : public IRhiInstance
	{
	public:
		VulkanInstance() = default;
		virtual ~VulkanInstance() override;

	public:
		virtual bool initialize() override;

	public:
		inline VkInstance getNativeInstance() const { return _instance; }

	private:
		VkInstance _instance = VK_NULL_HANDLE;
	};
}
