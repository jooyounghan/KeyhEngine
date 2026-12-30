#include "UISystemPch.h"
#include "UIRenderer.h"

#include "UIViewData.h"
#include "UIMsdfTexture.h"

namespace keyh
{
	UIRenderer::UIRenderer(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiPipelineManager* pipelineManager
	)
		: _rhiDevice(rhiDevice)
		, _uploadManager(uploadManager)
		, _pipelineManager(pipelineManager)
	{
		RhiBufferDesc desc;
		desc._dimension = EResourceDimension::Buffer;
		desc._width = sizeof(UIDrawArgument) * kMaxUIQuadCount;
		_uploadBuffer = RhiAsyncBuffer(_rhiDevice, _uploadManager, desc);
		_drawBuffer = RhiAsyncBuffer(_rhiDevice, _uploadManager, desc);
	}

	void UIRenderer::swapBuffers()
	{
		MemoryUtil::swap(_renderDrawCount, _uploadDrawCount);
		MemoryUtil::swap(_drawBuffer, _uploadBuffer);
	}

	bool UIRenderer::appendViewData(const UIViewData* viewData)
	{
		const UIViewElementData* root = viewData->getRoot();
		return root != nullptr && appendViewElementData(root);
	}

	bool UIRenderer::appendViewElementData(const UIViewElementData* elementData)
	{
		const UILayoutRect& rect = elementData->getLayoutData()._resolvedRect;
		const UIRenderData& renderData = elementData->getRenderData();
		if (hasFlag(renderData._flags, EUIRenderFlags::HasBackgroundColor) && rect._width > 0.0f && rect._height > 0.0f)
		{
			if (_uploadDrawCount == kMaxUIQuadCount)
			{
				KEYH_ASSERT_DEV(false, "UI draw count exceeded the maximum limit.");
				return false;
			}
			else
			{
				const uint32 id = _uploadDrawCount++;
				_uiDrawArguments[id]._rect[0] = rect._x;
				_uiDrawArguments[id]._rect[1] = rect._y;
				_uiDrawArguments[id]._rect[2] = rect._width;
				_uiDrawArguments[id]._rect[3] = rect._height;
				const sRGB& color = renderData._backgroundColor;
				// The UI shader writes to the UNorm target in sRGB space.
				_uiDrawArguments[id]._color[0] = static_cast<float>(color._r) / 255.0f;
				_uiDrawArguments[id]._color[1] = static_cast<float>(color._g) / 255.0f;
				_uiDrawArguments[id]._color[2] = static_cast<float>(color._b) / 255.0f;
				_uiDrawArguments[id]._color[3] = static_cast<float>(color._a) / 255.0f;
			}
		}

		for (const UIViewElementData* child : elementData->getChildren())
		{
			if (child == nullptr || appendViewElementData(child) == false)
				return false;
		}
		return true;
	}

	bool UIRenderer::uploadUIArguments(const Vector<const UIViewData*>& viewDataList)
	{
		_uploadDrawCount = 0;
		for (const UIViewData* viewData : viewDataList)
		{
			if (viewData == nullptr || appendViewData(viewData) == false)
				return false;
		}

		if (_uploadDrawCount == 0)
			return true;

		_uploadBuffer.update(_uiDrawArguments.data(), static_cast<uint32>(sizeof(UIDrawArgument)) * _uploadDrawCount);
		return true;
	}

	bool UIRenderer::draw(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const
	{
		if (commandList == nullptr || _pipelineManager == nullptr
			|| viewportWidth <= 0.0f
			|| viewportHeight <= 0.0f
			|| commandList->getQueueType() != ECommandQueueType::Direct)
			return false;

		if (_renderDrawCount == 0)
			return true;

		if (_drawBuffer.isValid() == false)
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
		commandList->setPipelineResourceBuffer(1, _drawBuffer.getBuffer(), EResourceStateFlag::NonPixelShaderResource);

		struct
		{
			float _viewport[4];
		} constants = { { viewportWidth, viewportHeight, 0.0f, 0.0f } };

		commandList->setPushConstants(0, &constants, sizeof(constants));
		commandList->drawInstanced(6, _renderDrawCount, 0, 0);
		return true;
	}

	bool UIRenderer::drawMsdf(
		IRhiCommandList* commandList
		, IRhiBuffer* arguments
		, uint32 count
		, const UIMsdfTexture& texture
		, uint32 samplerIndex
		, float viewportWidth
		, float viewportHeight
	) const
	{
		if (commandList == nullptr || arguments == nullptr || _pipelineManager == nullptr
			|| viewportWidth <= 0.0f || viewportHeight <= 0.0f
			|| commandList->getQueueType() != ECommandQueueType::Direct
			|| texture.isReady() == false || samplerIndex == kInvalidUint32)
			return false;
		if (count == 0)
			return true;

		static const FlyweightStringA pipelineName("UIText");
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
		commandList->setPipelineResourceBuffer(1, arguments, EResourceStateFlag::NonPixelShaderResource);

		struct
		{
			float _viewport[4];
			uint32 _textureIndex;
			uint32 _samplerIndex;
			uint32 _padding[2];
		} constants = { { viewportWidth, viewportHeight, texture.getDistanceRange(), 0.0f },
			texture.getTextureIndex(), samplerIndex, { 0, 0 } };
		commandList->setPushConstants(0, &constants, sizeof(constants));
		commandList->drawInstanced(6, count, 0, 0);
		return true;
	}
}
