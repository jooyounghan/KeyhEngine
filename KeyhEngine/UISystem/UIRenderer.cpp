#include "UISystemPch.h"
#include "UIRenderer.h"
#include "UIPropertyName.h"
#include "UIViewData.h"

#include "IRhiCommandList.h"
#include "IRhiPipelineObject.h"
#include "RhiPipelineManager.h"
#include "ShaderCommon.h"

#include <float.h>

namespace keyh
{
	struct UIQuadConstants
	{
		float _viewportAndOrigin[4];
		float _rectSize[4];
		float _color[4];
	};
	KEYH_STATIC_ASSERT(sizeof(UIQuadConstants) == sizeof(float) * 12, "UI quad constants must match the shader layout.");

	static int32 hexDigit(utf8 value)
	{
		if (value >= '0' && value <= '9')
			return value - '0';
		if (value >= 'a' && value <= 'f')
			return value - 'a' + 10;
		if (value >= 'A' && value <= 'F')
			return value - 'A' + 10;
		return -1;
	}

	UIRenderer::UIRenderer(const RhiPipelineManager* pipelineManager)
		: _pipelineManager(pipelineManager)
	{
	}

	bool UIRenderer::readBackgroundColor(const UIViewElementData& element, float color[4])
	{
		const HashMap<FlyweightStringA, StaticStringA>& properties = element.getProperties();
		HashMap<FlyweightStringA, StaticStringA>::ConstFindResult findResult = properties.find(UIPropertyName::BackgroundColor);
		if (findResult.isFound() == false)
			return false;

		const StaticStringA* value = findResult.value();
		const size_t length = value->length();
		if ((length != 7 && length != 9) || value->c_str()[0] != '#')
		{
			KEYH_ASSERT_DEV(false, "UI BackgroundColor must use #RRGGBB or #RRGGBBAA.");
			return false;
		}

		for (uint32 index = 0; index < 4; ++index)
		{
			if (index == 3 && length == 7)
			{
				color[index] = 1.0f;
				break;
			}
			const int32 high = hexDigit(value->c_str()[1 + index * 2]);
			const int32 low = hexDigit(value->c_str()[2 + index * 2]);
			if (high < 0 || low < 0)
			{
				KEYH_ASSERT_DEV(false, "UI BackgroundColor contains a non-hexadecimal digit.");
				return false;
			}
			color[index] = static_cast<float>(high * 16 + low) / 255.0f;
		}
		return true;
	}

	bool UIRenderer::draw(
		IRhiCommandList* commandList
		, const Vector<UILayoutElement>& elements
		, float viewportWidth
		, float viewportHeight
	) const
	{
		if (commandList == nullptr || _pipelineManager == nullptr
			|| viewportWidth <= 0.0f || viewportHeight <= 0.0f
			|| _finite(viewportWidth) == 0 || _finite(viewportHeight) == 0
			|| viewportWidth > 2147483520.0f || viewportHeight > 2147483520.0f
			|| commandList->getQueueType() != ECommandQueueType::Direct)
		{
			return false;
		}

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
		for (const UILayoutElement& element : elements)
		{
			if (element._element == nullptr)
				return false;
			UIQuadConstants constants = {};
			if (readBackgroundColor(*element._element, constants._color) == false)
				continue;
			if (element._rect._width <= 0.0f || element._rect._height <= 0.0f)
				continue;
			constants._viewportAndOrigin[0] = viewportWidth;
			constants._viewportAndOrigin[1] = viewportHeight;
			constants._viewportAndOrigin[2] = element._rect._x;
			constants._viewportAndOrigin[3] = element._rect._y;
			constants._rectSize[0] = element._rect._width;
			constants._rectSize[1] = element._rect._height;
			commandList->setPushConstants(0, &constants, sizeof(constants));
			commandList->drawInstanced(6, 1, 0, 0);
		}
		return true;
	}
}
