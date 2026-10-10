#pragma once
#include "IRhiTexture.h"

namespace keyh
{
	class VulkanTexture : public IRhiTexture
	{
	public:
		VulkanTexture(
			VkDevice device
			, VkPhysicalDevice physicalDevice
			, const RhiTextureDesc& desc
		);
		~VulkanTexture() override;

	public:
		inline VkImage getNativeImage() const { return _image; }
		inline bool markInitialLayoutTransition() { const bool wasInitial = !_hasRecordedInitialTransition; _hasRecordedInitialTransition = true; return wasInitial; }

	private:
		VkDevice		_device = VK_NULL_HANDLE;
		VkImage			_image = VK_NULL_HANDLE;
		VkDeviceMemory	_memory = VK_NULL_HANDLE;
		bool			_hasRecordedInitialTransition = false;
	};
}
