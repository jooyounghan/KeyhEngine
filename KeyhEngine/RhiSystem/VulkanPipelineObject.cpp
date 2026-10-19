#include "RhiSystemPch.h"
#include "VulkanPipelineObject.h"
#include "PipelineTemplate.h"
#include "ShaderCache.h"
#include "VulkanRhiConvert.h"

namespace keyh
{
	static void destroyShaderModules(VkDevice device, Vector<VkShaderModule>& shaderModules)
	{
		for (VkShaderModule shaderModule : shaderModules)
			vkDestroyShaderModule(device, shaderModule, nullptr);
	}

	VulkanPipelineObject::VulkanPipelineObject(VkDevice device, const PipelineTemplate* pipelineTemplate, const ShaderCache* shaderCache)
		: IRhiPipelineObject(pipelineTemplate, shaderCache)
		, _device(device)
		, _type(pipelineTemplate != nullptr ? pipelineTemplate->getType() : ERhiPipelineType::Count)
	{
		KEYH_ASSERT_DEV(pipelineTemplate != nullptr, "A pipeline template is required to create a Vulkan pipeline object.");
		KEYH_ASSERT_DEV(shaderCache != nullptr, "A shader cache is required to create a Vulkan pipeline object.");
		if (_device == VK_NULL_HANDLE || pipelineTemplate == nullptr || shaderCache == nullptr)
			return;

		Vector<VkShaderModule> shaderModules;
		Vector<VkPipelineShaderStageCreateInfo> shaderStages;
		Vector<StaticStringA> shaderEntryPoints;
		const Vector<ShaderEntry>& shaderEntries = pipelineTemplate->getShaderEntryList();
		shaderModules.reserve(shaderEntries.size());
		shaderStages.reserve(shaderEntries.size());
		shaderEntryPoints.reserve(shaderEntries.size());
		for (const ShaderEntry& shaderEntry : shaderEntries)
		{
			const ShaderBlob* shaderBlob = shaderCache->findShaderBlob(shaderEntry.getStage());
			const VkShaderStageFlagBits stage = toVulkanShaderStage(shaderEntry.getStage());
			if (shaderBlob == nullptr || shaderBlob->getShaderBlob().size() == 0 || stage == 0 || shaderBlob->getShaderBlob().size() % sizeof(uint32) != 0)
			{
				KEYH_ASSERT(false, "Vulkan pipeline shader cache must contain valid SPIR-V for every declared shader stage.");
				destroyShaderModules(_device, shaderModules);
				return;
			}

			VkShaderModuleCreateInfo moduleInfo = {};
			moduleInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
			moduleInfo.codeSize = shaderBlob->getShaderBlob().size();
			moduleInfo.pCode = reinterpret_cast<const uint32*>(shaderBlob->getShaderBlob().getBuffer());
			VkShaderModule shaderModule = VK_NULL_HANDLE;
			const VkResult moduleResult = vkCreateShaderModule(_device, &moduleInfo, nullptr, &shaderModule);
			if (moduleResult != VK_SUCCESS)
			{
				KEYH_ASSERT_ARGS(false, "Failed to create Vulkan shader module. VkResult: %d", moduleResult);
				destroyShaderModules(_device, shaderModules);
				return;
			}
			shaderModules.push_back(shaderModule);

			const StaticStringW& wideEntryPoint = shaderEntry.getEntryName();
			StaticStringA entryPoint = StaticStringA::toNarrowString(wideEntryPoint);
			if (entryPoint.empty())
			{
				KEYH_ASSERT(false, "Vulkan shader entry point name must convert to a non-empty UTF-8 string.");
				destroyShaderModules(_device, shaderModules);
				return;
			}
			const StaticStringA& entryPointRef = shaderEntryPoints.emplace_back(keyh::move(entryPoint));

			VkPipelineShaderStageCreateInfo& shaderStage = shaderStages.emplace_back();
			shaderStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
			shaderStage.stage = stage;
			shaderStage.module = shaderModule;
			shaderStage.pName = entryPointRef.c_str();
		}

		if (shaderStages.empty())
		{
			KEYH_ASSERT(false, "Vulkan pipeline template must declare at least one shader stage.");
			destroyShaderModules(_device, shaderModules);
			return;
		}

		VkPipelineLayoutCreateInfo layoutInfo = {};
		layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		VkResult result = vkCreatePipelineLayout(_device, &layoutInfo, nullptr, &_pipelineLayout);
		if (result != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan pipeline layout. VkResult: %d", result);
			destroyShaderModules(_device, shaderModules);
			return;
		}

		if (_type == ERhiPipelineType::Compute)
		{
			if (shaderStages.size() != 1 || shaderStages[0].stage != VK_SHADER_STAGE_COMPUTE_BIT)
			{
				KEYH_ASSERT(false, "Vulkan compute pipelines must declare exactly one compute shader stage.");
				destroyShaderModules(_device, shaderModules);
				return;
			}
			VkComputePipelineCreateInfo pipelineInfo = {};
			pipelineInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
			pipelineInfo.pNext = nullptr;
			pipelineInfo.stage = shaderStages[0];
			pipelineInfo.layout = _pipelineLayout;
			result = vkCreateComputePipelines(_device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &_pipeline);
		}
		else if (_type == ERhiPipelineType::Graphics)
		{
			const RhiInputLayoutDesc& inputLayout = pipelineTemplate->getInputLayout();
			Vector<VkVertexInputBindingDescription> vertexBindings;
			Vector<VkVertexInputAttributeDescription> vertexAttributes;
			vertexBindings.reserve(inputLayout._bindings.size());
			vertexAttributes.reserve(inputLayout._attributes.size());
			for (const RhiInputBindingDesc& binding : inputLayout._bindings)
			{
				VkVertexInputBindingDescription& nativeBinding = vertexBindings.emplace_back();
				nativeBinding.binding = binding._binding;
				nativeBinding.stride = binding._strideInBytes;
				nativeBinding.inputRate = binding._inputRate == EVertexInputRate::PerInstance ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX;
			}
			for (const RhiInputAttributeDesc& attribute : inputLayout._attributes)
			{
				VkVertexInputAttributeDescription& nativeAttribute = vertexAttributes.emplace_back();
				nativeAttribute.location = attribute._location;
				nativeAttribute.binding = attribute._binding;
				nativeAttribute.format = toVulkanFormat(attribute._format);
				nativeAttribute.offset = attribute._offsetInBytes;
				if (nativeAttribute.format == VK_FORMAT_UNDEFINED)
				{
					KEYH_ASSERT(false, "Vulkan vertex attribute format must have a supported Vulkan format mapping.");
					destroyShaderModules(_device, shaderModules);
					return;
				}
			}

			VkPipelineVertexInputStateCreateInfo vertexInput = {};
			vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
			vertexInput.vertexBindingDescriptionCount = static_cast<uint32>(vertexBindings.size());
			vertexInput.pVertexBindingDescriptions = vertexBindings.empty() ? nullptr : vertexBindings.data();
			vertexInput.vertexAttributeDescriptionCount = static_cast<uint32>(vertexAttributes.size());
			vertexInput.pVertexAttributeDescriptions = vertexAttributes.empty() ? nullptr : vertexAttributes.data();

			VkPipelineInputAssemblyStateCreateInfo inputAssembly = {};
			inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
			inputAssembly.topology = toVulkanPrimitiveTopology(pipelineTemplate->getPrimitiveTopologyType());
			if (inputAssembly.topology == VK_PRIMITIVE_TOPOLOGY_MAX_ENUM)
			{
				KEYH_ASSERT(false, "Vulkan graphics pipeline requires a supported primitive topology.");
				destroyShaderModules(_device, shaderModules);
				return;
			}

			VkPipelineViewportStateCreateInfo viewportState = {};
			viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
			viewportState.viewportCount = 1;
			viewportState.scissorCount = 1;
			VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
			VkPipelineDynamicStateCreateInfo dynamicState = {};
			dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
			dynamicState.dynamicStateCount = static_cast<uint32>(sizeof(dynamicStates) / sizeof(dynamicStates[0]));
			dynamicState.pDynamicStates = dynamicStates;

			VkPipelineRasterizationStateCreateInfo rasterizer = {};
			rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
			rasterizer.depthClampEnable = VK_FALSE;
			rasterizer.rasterizerDiscardEnable = VK_FALSE;
			rasterizer.polygonMode = pipelineTemplate->getRasterizerDesc()._fillMode == EFillMode::Wireframe ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL;
			switch (pipelineTemplate->getRasterizerDesc()._cullMode)
			{
			case ECullMode::Front: rasterizer.cullMode = VK_CULL_MODE_FRONT_BIT; break;
			case ECullMode::Back: rasterizer.cullMode = VK_CULL_MODE_BACK_BIT; break;
			default: rasterizer.cullMode = VK_CULL_MODE_NONE; break;
			}
			rasterizer.frontFace = pipelineTemplate->getRasterizerDesc()._frontCounterClockwise ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE;
			rasterizer.depthBiasEnable = pipelineTemplate->getRasterizerDesc()._depthBias != 0 || pipelineTemplate->getRasterizerDesc()._slopeScaledDepthBias != 0.f;
			rasterizer.depthBiasConstantFactor = static_cast<float>(pipelineTemplate->getRasterizerDesc()._depthBias);
			rasterizer.depthBiasSlopeFactor = pipelineTemplate->getRasterizerDesc()._slopeScaledDepthBias;
			rasterizer.lineWidth = 1.f;

			VkPipelineMultisampleStateCreateInfo multisample = {};
			multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
			multisample.rasterizationSamples = toVulkanSampleCount(pipelineTemplate->getSampleCount());
			if (multisample.rasterizationSamples == 0)
			{
				KEYH_ASSERT(false, "Vulkan pipeline sample count must map to a supported Vulkan sample count.");
				destroyShaderModules(_device, shaderModules);
				return;
			}

			const RhiDepthStencilDesc& depthStencilDesc = pipelineTemplate->getDepthStencilDesc();
			VkPipelineDepthStencilStateCreateInfo depthStencil = {};
			depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
			depthStencil.depthTestEnable = depthStencilDesc._depthEnable;
			depthStencil.depthWriteEnable = depthStencilDesc._depthWriteEnable;
			depthStencil.depthCompareOp = toVulkanCompareOp(depthStencilDesc._depthFunc);
			depthStencil.stencilTestEnable = depthStencilDesc._stencilEnable;
			depthStencil.front = toVulkanStencilState(depthStencilDesc._frontFace, depthStencilDesc._stencilReadMask, depthStencilDesc._stencilWriteMask);
			depthStencil.back = toVulkanStencilState(depthStencilDesc._backFace, depthStencilDesc._stencilReadMask, depthStencilDesc._stencilWriteMask);
			depthStencil.minDepthBounds = 0.f;
			depthStencil.maxDepthBounds = 1.f;

			Vector<VkPipelineColorBlendAttachmentState> blendAttachments;
			const Vector<EResourceFormat>& renderTargetFormats = pipelineTemplate->getRenderTargetFormats();
			const Vector<RhiRenderTargetBlendDesc>& renderTargetBlendDescs = pipelineTemplate->getBlendDesc()._renderTarget;
			if (renderTargetFormats.size() > RhiMaxRenderTargets || (renderTargetBlendDescs.size() > 1 && renderTargetBlendDescs.size() != renderTargetFormats.size()))
			{
				KEYH_ASSERT(false, "Vulkan pipeline render target formats and blend descriptions must have compatible counts.");
				destroyShaderModules(_device, shaderModules);
				return;
			}
			blendAttachments.resize(renderTargetFormats.size());
			for (uint32 index = 0; index < blendAttachments.size(); ++index)
			{
				const RhiRenderTargetBlendDesc defaultBlendDesc;
				const RhiRenderTargetBlendDesc& blendDesc = renderTargetBlendDescs.empty() ? defaultBlendDesc : renderTargetBlendDescs[renderTargetBlendDescs.size() == 1 ? 0 : index];
				VkPipelineColorBlendAttachmentState& attachment = blendAttachments[index];
				attachment.blendEnable = blendDesc._blendEnable;
				attachment.srcColorBlendFactor = toVulkanBlendFactor(blendDesc._srcBlend);
				attachment.dstColorBlendFactor = toVulkanBlendFactor(blendDesc._destBlend);
				attachment.colorBlendOp = toVulkanBlendOp(blendDesc._blendOp);
				attachment.srcAlphaBlendFactor = toVulkanBlendFactor(blendDesc._srcBlendAlpha);
				attachment.dstAlphaBlendFactor = toVulkanBlendFactor(blendDesc._destBlendAlpha);
				attachment.alphaBlendOp = toVulkanBlendOp(blendDesc._blendOpAlpha);
				attachment.colorWriteMask = toVulkanColorWriteMask(blendDesc._renderTargetWriteMask);
			}
			VkPipelineColorBlendStateCreateInfo colorBlend = {};
			colorBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
			colorBlend.logicOpEnable = pipelineTemplate->getBlendDesc()._renderTarget.empty() ? VK_FALSE : pipelineTemplate->getBlendDesc()._renderTarget[0]._logicOpEnable;
			colorBlend.logicOp = pipelineTemplate->getBlendDesc()._renderTarget.empty() ? VK_LOGIC_OP_NO_OP : toVulkanLogicOp(pipelineTemplate->getBlendDesc()._renderTarget[0]._logicOp);
			colorBlend.attachmentCount = static_cast<uint32>(blendAttachments.size());
			colorBlend.pAttachments = blendAttachments.empty() ? nullptr : blendAttachments.data();

			Vector<VkFormat> colorFormats;
			colorFormats.reserve(renderTargetFormats.size());
			for (EResourceFormat format : renderTargetFormats)
			{
				const VkFormat vulkanFormat = toVulkanFormat(format);
				if (vulkanFormat == VK_FORMAT_UNDEFINED)
				{
					KEYH_ASSERT(false, "Vulkan pipeline render target format must have a supported Vulkan format mapping.");
					destroyShaderModules(_device, shaderModules);
					return;
				}
				colorFormats.push_back(vulkanFormat);
			}
			VkPipelineRenderingCreateInfo renderingInfo = {};
			renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
			renderingInfo.colorAttachmentCount = static_cast<uint32>(colorFormats.size());
			renderingInfo.pColorAttachmentFormats = colorFormats.empty() ? nullptr : colorFormats.data();
			renderingInfo.depthAttachmentFormat = pipelineTemplate->getDepthStencilFormat() == EResourceFormat::Unknown ? VK_FORMAT_UNDEFINED : toVulkanFormat(pipelineTemplate->getDepthStencilFormat());
			renderingInfo.stencilAttachmentFormat = renderingInfo.depthAttachmentFormat;
			VkGraphicsPipelineCreateInfo pipelineInfo = {};
			pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
			pipelineInfo.pNext = &renderingInfo;
			pipelineInfo.stageCount = static_cast<uint32>(shaderStages.size());
			pipelineInfo.pStages = shaderStages.data();
			pipelineInfo.pVertexInputState = &vertexInput;
			pipelineInfo.pInputAssemblyState = &inputAssembly;
			pipelineInfo.pViewportState = &viewportState;
			pipelineInfo.pRasterizationState = &rasterizer;
			pipelineInfo.pMultisampleState = &multisample;
			pipelineInfo.pDepthStencilState = &depthStencil;
			pipelineInfo.pColorBlendState = &colorBlend;
			pipelineInfo.pDynamicState = &dynamicState;
			pipelineInfo.layout = _pipelineLayout;
			pipelineInfo.renderPass = VK_NULL_HANDLE;
			result = vkCreateGraphicsPipelines(_device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &_pipeline);
		}
		else
			KEYH_ASSERT(false, "Vulkan pipeline type must be Graphics or Compute.");

		destroyShaderModules(_device, shaderModules);
		if (result != VK_SUCCESS)
			KEYH_ASSERT_ARGS(false, "Failed to create Vulkan pipeline. VkResult: %d", result);
	}

	VulkanPipelineObject::~VulkanPipelineObject()
	{
		if (_pipeline != VK_NULL_HANDLE)
			vkDestroyPipeline(_device, _pipeline, nullptr);
		if (_pipelineLayout != VK_NULL_HANDLE)
			vkDestroyPipelineLayout(_device, _pipelineLayout, nullptr);
	}
}
