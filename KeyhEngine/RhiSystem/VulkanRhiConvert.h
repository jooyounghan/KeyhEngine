#pragma once
#include "IRhiBuffer.h"
#include "IRhiTexture.h"
#include "RhiShaderReflectLayout.h"

namespace keyh
{
	inline bool toRhiDescriptorType(const SpvReflectDescriptorBinding& binding, EDescriptorType* descriptorType)
	{
		KEYH_ASSERT_DEV(descriptorType != nullptr, "Descriptor type output is required when converting a SPIR-V descriptor binding.");
		if (descriptorType == nullptr)
			return false;

		switch (binding.descriptor_type)
		{
		case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLER:
			*descriptorType = EDescriptorType::Sampler;
			return true;
		case SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
			*descriptorType = EDescriptorType::SampledImage;
			return true;
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:
			*descriptorType = EDescriptorType::StorageImage;
			return true;
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
			*descriptorType = EDescriptorType::UniformBuffer;
			return true;
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER:
		case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
			*descriptorType = (binding.decoration_flags & SPV_REFLECT_DECORATION_NON_WRITABLE) != 0
				? EDescriptorType::StorageBufferReadOnly
				: EDescriptorType::StorageBufferReadWrite;
			return true;
		default:
			return false;
		}
	}

	inline VkShaderStageFlagBits toVulkanShaderStage(EShaderStage stage)
	{
		switch (stage)
		{
		case EShaderStage::Compute: return VK_SHADER_STAGE_COMPUTE_BIT;
		case EShaderStage::Vertex: return VK_SHADER_STAGE_VERTEX_BIT;
		case EShaderStage::Pixel: return VK_SHADER_STAGE_FRAGMENT_BIT;
		case EShaderStage::Hull: return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
		case EShaderStage::Domain: return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
		case EShaderStage::Geometry: return VK_SHADER_STAGE_GEOMETRY_BIT;
		default: return static_cast<VkShaderStageFlagBits>(0);
		}
	}

	inline VkCompareOp toVulkanCompareOp(EComparisonFunction function)
	{
		switch (function)
		{
		case EComparisonFunction::Never: return VK_COMPARE_OP_NEVER;
		case EComparisonFunction::Less: return VK_COMPARE_OP_LESS;
		case EComparisonFunction::Equal: return VK_COMPARE_OP_EQUAL;
		case EComparisonFunction::LessEqual: return VK_COMPARE_OP_LESS_OR_EQUAL;
		case EComparisonFunction::Greater: return VK_COMPARE_OP_GREATER;
		case EComparisonFunction::NotEqual: return VK_COMPARE_OP_NOT_EQUAL;
		case EComparisonFunction::GreaterEqual: return VK_COMPARE_OP_GREATER_OR_EQUAL;
		case EComparisonFunction::Always: return VK_COMPARE_OP_ALWAYS;
		default: return VK_COMPARE_OP_ALWAYS;
		}
	}

	inline VkStencilOp toVulkanStencilOp(EStencilOp operation)
	{
		switch (operation)
		{
		case EStencilOp::Keep: return VK_STENCIL_OP_KEEP;
		case EStencilOp::Zero: return VK_STENCIL_OP_ZERO;
		case EStencilOp::Replace: return VK_STENCIL_OP_REPLACE;
		case EStencilOp::IncrSat: return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
		case EStencilOp::DecrSat: return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
		case EStencilOp::Invert: return VK_STENCIL_OP_INVERT;
		case EStencilOp::Incr: return VK_STENCIL_OP_INCREMENT_AND_WRAP;
		case EStencilOp::Decr: return VK_STENCIL_OP_DECREMENT_AND_WRAP;
		default: return VK_STENCIL_OP_KEEP;
		}
	}

	inline VkStencilOpState toVulkanStencilState(const RhiDepthStencilOpDesc& desc, uint32 readMask, uint32 writeMask)
	{
		VkStencilOpState state = {};
		state.failOp = toVulkanStencilOp(desc._stencilFailOp);
		state.passOp = toVulkanStencilOp(desc._stencilPassOp);
		state.depthFailOp = toVulkanStencilOp(desc._stencilDepthFailOp);
		state.compareOp = toVulkanCompareOp(desc._stencilFunc);
		state.compareMask = readMask;
		state.writeMask = writeMask;
		state.reference = 0;
		return state;
	}

	inline VkBlendFactor toVulkanBlendFactor(EBlendFactor factor)
	{
		switch (factor)
		{
		case EBlendFactor::Zero: return VK_BLEND_FACTOR_ZERO;
		case EBlendFactor::One: return VK_BLEND_FACTOR_ONE;
		case EBlendFactor::SrcColor: return VK_BLEND_FACTOR_SRC_COLOR;
		case EBlendFactor::InvSrcColor: return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
		case EBlendFactor::SrcAlpha: return VK_BLEND_FACTOR_SRC_ALPHA;
		case EBlendFactor::InvSrcAlpha: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		case EBlendFactor::DstAlpha: return VK_BLEND_FACTOR_DST_ALPHA;
		case EBlendFactor::InvDstAlpha: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
		case EBlendFactor::DstColor: return VK_BLEND_FACTOR_DST_COLOR;
		case EBlendFactor::InvDstColor: return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
		case EBlendFactor::SrcAlphaSat: return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
		case EBlendFactor::ConstantColor: return VK_BLEND_FACTOR_CONSTANT_COLOR;
		case EBlendFactor::InvConstantColor: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
		case EBlendFactor::Src1Color: return VK_BLEND_FACTOR_SRC1_COLOR;
		case EBlendFactor::InvSrc1Color: return VK_BLEND_FACTOR_ONE_MINUS_SRC1_COLOR;
		case EBlendFactor::Src1Alpha: return VK_BLEND_FACTOR_SRC1_ALPHA;
		case EBlendFactor::InvSrc1Alpha: return VK_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA;
		default: return VK_BLEND_FACTOR_ONE;
		}
	}

	inline VkBlendOp toVulkanBlendOp(EBlendOp operation)
	{
		switch (operation)
		{
		case EBlendOp::Add: return VK_BLEND_OP_ADD;
		case EBlendOp::Subtract: return VK_BLEND_OP_SUBTRACT;
		case EBlendOp::RevSubtract: return VK_BLEND_OP_REVERSE_SUBTRACT;
		case EBlendOp::Min: return VK_BLEND_OP_MIN;
		case EBlendOp::Max: return VK_BLEND_OP_MAX;
		default: return VK_BLEND_OP_ADD;
		}
	}

	inline VkLogicOp toVulkanLogicOp(ELogicOp operation)
	{
		switch (operation)
		{
		case ELogicOp::Clear: return VK_LOGIC_OP_CLEAR;
		case ELogicOp::Set: return VK_LOGIC_OP_SET;
		case ELogicOp::Copy: return VK_LOGIC_OP_COPY;
		case ELogicOp::CopyInverted: return VK_LOGIC_OP_COPY_INVERTED;
		case ELogicOp::Noop: return VK_LOGIC_OP_NO_OP;
		case ELogicOp::Invert: return VK_LOGIC_OP_INVERT;
		case ELogicOp::And: return VK_LOGIC_OP_AND;
		case ELogicOp::Nand: return VK_LOGIC_OP_NAND;
		case ELogicOp::Or: return VK_LOGIC_OP_OR;
		case ELogicOp::Nor: return VK_LOGIC_OP_NOR;
		case ELogicOp::Xor: return VK_LOGIC_OP_XOR;
		case ELogicOp::Equiv: return VK_LOGIC_OP_EQUIVALENT;
		case ELogicOp::AndReverse: return VK_LOGIC_OP_AND_REVERSE;
		case ELogicOp::AndInverted: return VK_LOGIC_OP_AND_INVERTED;
		case ELogicOp::OrReverse: return VK_LOGIC_OP_OR_REVERSE;
		case ELogicOp::OrInverted: return VK_LOGIC_OP_OR_INVERTED;
		default: return VK_LOGIC_OP_NO_OP;
		}
	}

	inline VkColorComponentFlags toVulkanColorWriteMask(EColorWriteMask mask)
	{
		const uint32 bits = static_cast<uint32>(mask);
		VkColorComponentFlags result = 0;
		if ((bits & static_cast<uint32>(EColorWriteMask::Red)) != 0) result |= VK_COLOR_COMPONENT_R_BIT;
		if ((bits & static_cast<uint32>(EColorWriteMask::Green)) != 0) result |= VK_COLOR_COMPONENT_G_BIT;
		if ((bits & static_cast<uint32>(EColorWriteMask::Blue)) != 0) result |= VK_COLOR_COMPONENT_B_BIT;
		if ((bits & static_cast<uint32>(EColorWriteMask::Alpha)) != 0) result |= VK_COLOR_COMPONENT_A_BIT;
		return result;
	}

	inline VkPrimitiveTopology toVulkanPrimitiveTopology(EPrimitiveTopologyType topology)
	{
		switch (topology)
		{
		case EPrimitiveTopologyType::Point: return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
		case EPrimitiveTopologyType::Line: return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
		case EPrimitiveTopologyType::Triangle: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		default: return VK_PRIMITIVE_TOPOLOGY_MAX_ENUM;
		}
	}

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
		case EResourceFormat::R32G32B32_Float: return VK_FORMAT_R32G32B32_SFLOAT;
		case EResourceFormat::R32G32_Float: return VK_FORMAT_R32G32_SFLOAT;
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
