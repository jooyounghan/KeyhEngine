#pragma once
#include "IRhiPipelineObject.h"

namespace keyh
{
	class PipelineTemplate;
	class ShaderCache;

	class VulkanPipelineObject : public IRhiPipelineObject
	{
	public:
		VulkanPipelineObject(VkDevice device, const PipelineTemplate* pipelineTemplate, const ShaderCache* shaderCache);
		virtual ~VulkanPipelineObject() override;

	public:
		inline virtual ERhiPipelineType getType() const override { return _type; }
		inline virtual bool isValid() const override { return _pipeline != VK_NULL_HANDLE && _pipelineLayout != VK_NULL_HANDLE; }
		inline VkPipeline getNativePipeline() const { return _pipeline; }
		inline VkPipelineLayout getNativePipelineLayout() const { return _pipelineLayout; }

	private:
		VkDevice				_device = VK_NULL_HANDLE;
		const ERhiPipelineType	_type;
		VkPipelineLayout		_pipelineLayout = VK_NULL_HANDLE;
		VkPipeline				_pipeline = VK_NULL_HANDLE;
	};
}
