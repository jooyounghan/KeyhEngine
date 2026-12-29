#include "UISystemPch.h"
#include "UIRenderer.h"
#include "UIDrawCommand.h"

#include "IRhiBuffer.h"
#include "IRhiCommandList.h"
#include "IRhiDevice.h"
#include "IRhiPipelineObject.h"
#include "RhiPipelineManager.h"
#include "ShaderCommon.h"

#include <float.h>

namespace keyh
{
	struct UIFrameConstants
	{
		float _viewport[4];
	};

	KEYH_STATIC_ASSERT(sizeof(UIFrameConstants) == sizeof(float) * 4, "UI frame constants must match the shader layout.");
	KEYH_STATIC_ASSERT(sizeof(UIQuadData) == sizeof(float) * 4, "UI quad data must match the shader layout.");
	KEYH_STATIC_ASSERT(sizeof(UIDrawArgument) == sizeof(float) * 4, "UI draw arguments must match the shader layout.");
	KEYH_STATIC_ASSERT(sizeof(UIDrawCommand) == sizeof(uint32) * 2, "UI draw commands must match the shader layout.");

	UIRenderer::UIRenderer(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiPipelineManager* pipelineManager
	)
		: _rhiDevice(rhiDevice)
		, _uploadManager(uploadManager)
		, _pipelineManager(pipelineManager)
	{
	}

	void UIRenderer::beginFrame()
	{
		_drawData.clear();
		_collecting = true;
		_prepared = false;
	}

	bool UIRenderer::prepare(const UIViewData& viewData)
	{
		if (_collecting == false)
			return false;
		if (UIDrawCommandGenerator::append(viewData, _drawData) == false)
		{
			_collecting = false;
			return false;
		}
		return true;
	}

	bool UIRenderer::endPrepare()
	{
		if (_collecting == false)
			return false;
		_collecting = false;
		if (_rhiDevice == nullptr || _uploadManager == nullptr)
			return false;
		if (_drawData._count == 0)
		{
			_prepared = true;
			return true;
		}

		if (_quadBuffer.getBuffer() == nullptr)
		{
			RhiBufferDesc desc;
			desc._dimension = EResourceDimension::Buffer;
			desc._width = sizeof(UIQuadData) * kMaxUIQuadCount;
			_quadBuffer = RhiAsyncBuffer(_rhiDevice, _uploadManager, desc);
			desc._width = sizeof(UIDrawArgument) * kMaxUIQuadCount;
			_argumentBuffer = RhiAsyncBuffer(_rhiDevice, _uploadManager, desc);
			desc._width = sizeof(UIDrawCommand) * kMaxUIQuadCount;
			_commandBuffer = RhiAsyncBuffer(_rhiDevice, _uploadManager, desc);
		}
		if (_quadBuffer.getBuffer() == nullptr || _argumentBuffer.getBuffer() == nullptr
			|| _commandBuffer.getBuffer() == nullptr || _quadBuffer.getBuffer()->isValid() == false
			|| _argumentBuffer.getBuffer()->isValid() == false || _commandBuffer.getBuffer()->isValid() == false)
			return false;

		_quadBuffer.update(_drawData._quads.data(), static_cast<uint32>(sizeof(UIQuadData)) * _drawData._count);
		_argumentBuffer.update(_drawData._arguments.data(), static_cast<uint32>(sizeof(UIDrawArgument)) * _drawData._count);
		_commandBuffer.update(_drawData._commands.data(), static_cast<uint32>(sizeof(UIDrawCommand)) * _drawData._count);
		_prepared = true;
		return true;
	}

	bool UIRenderer::draw(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const
	{
		if (commandList == nullptr || _pipelineManager == nullptr
			|| viewportWidth <= 0.0f || viewportHeight <= 0.0f
			|| _finite(viewportWidth) == 0 || _finite(viewportHeight) == 0
			|| viewportWidth > 2147483520.0f || viewportHeight > 2147483520.0f
			|| commandList->getQueueType() != ECommandQueueType::Direct)
			return false;
		if (_prepared == false)
			return false;
		if (_drawData._count == 0)
			return true;
		if (_quadBuffer.isValid() == false || _argumentBuffer.isValid() == false || _commandBuffer.isValid() == false)
			return false;

		static const FlyweightStringA pipelineName("UIQuad");
		const IRhiPipelineObject* pipeline = _pipelineManager->getPipelineObject(ShaderTag::getShaderID(pipelineName));
		if (pipeline == nullptr)
			return false;

		RhiViewport viewport;
		viewport.width = viewportWidth;
		viewport.height = viewportHeight;
		commandList->setViewports(&viewport, 1);
		RhiRect scissor;
		scissor.right = static_cast<int32>(viewportWidth);
		scissor.bottom = static_cast<int32>(viewportHeight);
		commandList->setScissorRects(&scissor, 1);
		commandList->setPipeline(pipeline);
		commandList->setPrimitiveTopology(EPrimitiveTopologyType::Triangle);
		commandList->setPipelineResourceBuffer(1, _quadBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
		commandList->setPipelineResourceBuffer(2, _argumentBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
		commandList->setPipelineResourceBuffer(3, _commandBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);
		const UIFrameConstants constants = { { viewportWidth, viewportHeight, 0.0f, 0.0f } };
		commandList->setPushConstants(0, &constants, sizeof(constants));
		commandList->drawInstanced(6, _drawData._count, 0, 0);
		return true;
	}
}