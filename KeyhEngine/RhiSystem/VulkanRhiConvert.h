#pragma once
#include "IRhiBuffer.h"
#include "IRhiTexture.h"

namespace keyh
{
	inline VkMemoryPropertyFlags toVulkanMemoryPropertyFlags(EHeapType heapType)
	{
		switch (heapType)
		{
		case EHeapType::Default: return VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		case EHeapType::Upload:
		case EHeapType::Readback: return VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
		default: return 0;
		}
	}

	inline VkBufferUsageFlags toVulkanBufferUsageFlags()
	{
		return VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
	}

	inline VkSampleCountFlagBits toVulkanSampleCount(uint32 sampleCount)
	{
		switch (sampleCount)
		{
		case 1: return VK_SAMPLE_COUNT_1_BIT;
		case 2: return VK_SAMPLE_COUNT_2_BIT;
		case 4: return VK_SAMPLE_COUNT_4_BIT;
		case 8: return VK_SAMPLE_COUNT_8_BIT;
		case 16: return VK_SAMPLE_COUNT_16_BIT;
		case 32: return VK_SAMPLE_COUNT_32_BIT;
		case 64: return VK_SAMPLE_COUNT_64_BIT;
		default: return static_cast<VkSampleCountFlagBits>(0);
		}
	}

	inline VkIndexType toVulkanIndexType(EIndexFormat format)
	{
		switch (format)
		{
		case EIndexFormat::UInt16: return VK_INDEX_TYPE_UINT16;
		case EIndexFormat::UInt32: return VK_INDEX_TYPE_UINT32;
		default: return VK_INDEX_TYPE_MAX_ENUM;
		}
	}

	inline VkFormat toVulkanFormat(EResourceFormat format)
	{
		switch (format)
		{
		case EResourceFormat::R32G32B32A32_Float: return VK_FORMAT_R32G32B32A32_SFLOAT;
		case EResourceFormat::B8G8R8A8_UNorm: return VK_FORMAT_B8G8R8A8_UNORM;
		case EResourceFormat::R8G8B8A8_UNorm: return VK_FORMAT_R8G8B8A8_UNORM;
		case EResourceFormat::R32_Float: return VK_FORMAT_R32_SFLOAT;
		default: return VK_FORMAT_UNDEFINED;
		}
	}

	inline VkImageType toVulkanImageType(EResourceDimension dimension)
	{
		switch (dimension)
		{
		case EResourceDimension::Texture1D: return VK_IMAGE_TYPE_1D;
		case EResourceDimension::Texture2D: return VK_IMAGE_TYPE_2D;
		case EResourceDimension::Texture3D: return VK_IMAGE_TYPE_3D;
		default: return VK_IMAGE_TYPE_MAX_ENUM;
		}
	}

	inline VkAccessFlags toVulkanAccessFlags(EResourceState state)
	{
		const uint32 stateFlags = static_cast<uint32>(state);
		VkAccessFlags accessFlags = 0;
		if ((stateFlags & static_cast<uint32>(EResourceState::VertexAndConstantBuffer)) != 0) accessFlags |= VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_UNIFORM_READ_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::IndexBuffer)) != 0) accessFlags |= VK_ACCESS_INDEX_READ_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::RenderTarget)) != 0) accessFlags |= VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::UnorderedAccess)) != 0) accessFlags |= VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::DepthWrite)) != 0) accessFlags |= VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::DepthRead)) != 0) accessFlags |= VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::NonPixelShaderResource)) != 0 || (stateFlags & static_cast<uint32>(EResourceState::PixelShaderResource)) != 0) accessFlags |= VK_ACCESS_SHADER_READ_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::IndirectArgument)) != 0) accessFlags |= VK_ACCESS_INDIRECT_COMMAND_READ_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::CopyDest)) != 0 || (stateFlags & static_cast<uint32>(EResourceState::ResolveDest)) != 0) accessFlags |= VK_ACCESS_TRANSFER_WRITE_BIT;
		if ((stateFlags & static_cast<uint32>(EResourceState::CopySource)) != 0 || (stateFlags & static_cast<uint32>(EResourceState::ResolveSource)) != 0) accessFlags |= VK_ACCESS_TRANSFER_READ_BIT;
		return accessFlags;
	}

	inline VkImageLayout toVulkanImageLayout(EResourceState state)
	{
		const uint32 stateFlags = static_cast<uint32>(state);
		if ((stateFlags & static_cast<uint32>(EResourceState::RenderTarget)) != 0) return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		if ((stateFlags & static_cast<uint32>(EResourceState::DepthWrite)) != 0) return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		if ((stateFlags & static_cast<uint32>(EResourceState::DepthRead)) != 0) return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
		if ((stateFlags & static_cast<uint32>(EResourceState::CopyDest)) != 0 || (stateFlags & static_cast<uint32>(EResourceState::ResolveDest)) != 0) return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		if ((stateFlags & static_cast<uint32>(EResourceState::CopySource)) != 0 || (stateFlags & static_cast<uint32>(EResourceState::ResolveSource)) != 0) return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
		if ((stateFlags & static_cast<uint32>(EResourceState::PixelShaderResource)) != 0 || (stateFlags & static_cast<uint32>(EResourceState::NonPixelShaderResource)) != 0) return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		return VK_IMAGE_LAYOUT_GENERAL;
	}

	inline VkImageUsageFlags toVulkanImageUsageFlags(EResourceFlag flags)
	{
		const uint32 resourceFlags = static_cast<uint32>(flags);
		VkImageUsageFlags usageFlags = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		if ((resourceFlags & static_cast<uint32>(EResourceFlag::DenyShaderResource)) == 0) usageFlags |= VK_IMAGE_USAGE_SAMPLED_BIT;
		if ((resourceFlags & static_cast<uint32>(EResourceFlag::RenderTarget)) != 0) usageFlags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		if ((resourceFlags & static_cast<uint32>(EResourceFlag::DepthStencil)) != 0) usageFlags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		if ((resourceFlags & static_cast<uint32>(EResourceFlag::UnorderedAccess)) != 0) usageFlags |= VK_IMAGE_USAGE_STORAGE_BIT;
		return usageFlags;
	}

	inline VkImageAspectFlags toVulkanImageAspectFlags(EResourceFlag flags)
	{
		return (static_cast<uint32>(flags) & static_cast<uint32>(EResourceFlag::DepthStencil)) != 0
			? VK_IMAGE_ASPECT_DEPTH_BIT
			: VK_IMAGE_ASPECT_COLOR_BIT;
	}

	inline bool isVulkanImageResourceFlagSetSupported(EResourceFlag flags)
	{
		return (static_cast<uint32>(flags) & static_cast<uint32>(EResourceFlag::AccelerationStructure)) == 0;
	}
}
