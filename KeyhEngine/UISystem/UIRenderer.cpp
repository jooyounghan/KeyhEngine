#include "UISystemPch.h"
#include "UIRenderer.h"

#include "UIViewData.h"
#include "UIMsdfTexture.h"
#include "UIFontData.h"
#include "UIFontManager.h"

namespace keyh
{
	UIRenderer::UIRenderer(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
		, const RhiPipelineManager* pipelineManager
		, const UIFontManager* fontManager
		, uint32 samplerIndex
	)
		: _fontManager(fontManager)
		, _samplerIndex(samplerIndex)
		, _rhiDevice(rhiDevice)
		, _uploadManager(uploadManager)
		, _pipelineManager(pipelineManager)
	{
		RhiBufferDesc desc;
		desc._dimension = EResourceDimension::Buffer;
		desc._width = sizeof(UIDrawArgument) * kMaxUIQuadCount;
		_uploadBuffer = RhiAsyncBuffer(_rhiDevice, _uploadManager, desc);
		_drawBuffer = RhiAsyncBuffer(_rhiDevice, _uploadManager, desc);

	}

	UIRenderer::UITextBatch::UITextBatch(IRhiDevice* device, RhiUploadManager* uploadManager, const UIFontData* font)
		: _font(font)
	{
		RhiBufferDesc desc;
		desc._dimension = EResourceDimension::Buffer;
		desc._width = sizeof(UIMsdfDrawArgument) * kMaxUIMsdfGlyphCount;
		_uploadBuffer = RhiAsyncBuffer(device, uploadManager, desc);
		_drawBuffer = RhiAsyncBuffer(device, uploadManager, desc);
	}

	void UIRenderer::UITextBatch::swapBuffers()
	{
		MemoryUtil::swap(_drawBuffer, _uploadBuffer);
		_renderCount = _uploadCount;
		_uploadCount = 0;
		_arguments.clear();
	}

	void UIRenderer::swapBuffers()
	{
		MemoryUtil::swap(_renderDrawCount, _uploadDrawCount);
		MemoryUtil::swap(_drawBuffer, _uploadBuffer);
		for (const Ptr<UITextBatch>& batch : _textBatches)
			batch->swapBuffers();
	}

	bool UIRenderer::uploadUIArguments(const Vector<const UIViewData*>& viewDataList)
	{
		_uploadDrawCount = 0;
		for (const Ptr<UITextBatch>& batch : _textBatches)
			batch->_arguments.clear();

		for (const UIViewData* viewData : viewDataList)
		{
			if (viewData == nullptr || appendViewData(viewData) == false)
				return false;
		}

		if (_uploadDrawCount != 0)
			_uploadBuffer.update(_uiDrawArguments.data(), static_cast<uint32>(sizeof(UIDrawArgument)) * _uploadDrawCount);

		for (const Ptr<UITextBatch>& batch : _textBatches)
		{
			batch->_uploadCount = 0;
			if (batch->_arguments.empty())
				continue;

			if (batch->_uploadBuffer.getBuffer() == nullptr)
				return false;

			batch->_uploadBuffer.update(
				batch->_arguments.data()
				, static_cast<uint32>(sizeof(UIMsdfDrawArgument) * batch->_arguments.size())
			);

			batch->_uploadCount = static_cast<uint32>(batch->_arguments.size());
		}
		return true;
	}

	bool UIRenderer::draw(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const
	{
		if (drawQuads(commandList, viewportWidth, viewportHeight) == false)
			return false;

		for (const Ptr<UITextBatch>& batch : _textBatches)
		{
			if (batch->_renderCount == 0)
				continue;

			if (batch->_drawBuffer.isValid() == false)
				return false;

			if (drawMsdf(commandList
				, batch->_drawBuffer.getBuffer()
				, batch->_renderCount
				, batch->_font->getTexture()
				, _samplerIndex
				, viewportWidth
				, viewportHeight) == false)
				return false;
		}
		return true;
	}
	bool UIRenderer::drawQuads(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const
	{
		if (commandList == nullptr 
			|| _pipelineManager == nullptr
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

	bool UIRenderer::drawMsdf(IRhiCommandList* commandList, IRhiBuffer* arguments, uint32 count,
		const UIMsdfTexture& texture, uint32 samplerIndex, float viewportWidth, float viewportHeight) const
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

	bool UIRenderer::buildLayout(const UIFontData& font, const UIMsdfAtlas& atlas, const StaticStringA& text,
		const float2& origin, float fontSize, const float4& color, Vector<UIMsdfDrawArgument>& arguments)
	{
		const char* bytes = text.c_str();
		Vector<uint32> codePoints;
		for (size_t index = 0; index < text.length();)
		{
			const uint8 first = static_cast<uint8>(bytes[index++]);
			uint32 value = first;
			uint32 remaining = 0;
			uint32 minimum = 0;
			if (first < 0x80)
			{
				codePoints.push_back(value);
				continue;
			}
			if (first >= 0xC2 && first <= 0xDF) { value = first & 0x1F; remaining = 1; minimum = 0x80; }
			else if (first >= 0xE0 && first <= 0xEF) { value = first & 0x0F; remaining = 2; minimum = 0x800; }
			else if (first >= 0xF0 && first <= 0xF4) { value = first & 0x07; remaining = 3; minimum = 0x10000; }
			else return false;

			if (remaining > text.length() - index)
				return false;
			for (uint32 offset = 0; offset < remaining; ++offset)
			{
				const uint8 next = static_cast<uint8>(bytes[index++]);
				if ((next & 0xC0) != 0x80)
					return false;
				value = (value << 6) | (next & 0x3F);
			}
			if (value < minimum || value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF))
				return false;
			codePoints.push_back(value);
		}
		return buildLayout(font, atlas, codePoints.data(), codePoints.size(), origin, fontSize, color, arguments);
	}

	bool UIRenderer::buildLayout(const UIFontData& font, const UIMsdfAtlas& atlas,
		const uint32* codePoints, size_t length, const float2& origin, float fontSize,
		const float4& color, Vector<UIMsdfDrawArgument>& arguments)
	{
		if ((codePoints == nullptr && length != 0) || font.getMetrics()._unitsPerEm == 0
			|| !(fontSize > 0.0f && fontSize <= FLT_MAX)
			|| atlas._width == 0 || atlas._height == 0)
			return false;

		const float scale = fontSize / static_cast<float>(font.getMetrics()._unitsPerEm);
		const float lineHeight = (font.getMetrics()._ascent + font.getMetrics()._descent + font.getMetrics()._lineGap) * scale;
		if (!(lineHeight > 0.0f))
			return false;

		float penX = origin._x;
		float baseline = origin._y + font.getMetrics()._ascent * scale;
		Vector<UIMsdfDrawArgument> result;
		for (size_t index = 0; index < length; ++index)
		{
			const uint32 codePoint = codePoints[index];
			if (codePoint == '\r')
				continue;
			if (codePoint == '\n')
			{
				penX = origin._x;
				baseline += lineHeight;
				continue;
			}

			uint16 glyphIndex = 0;
			float advance = 0.0f;
			if (font.getGlyphMetrics(codePoint, glyphIndex, advance) == false)
				return false;

			const UIMsdfGlyph* glyph = nullptr;
			for (size_t glyphOffset = 0; glyphOffset < atlas._glyphs.size(); ++glyphOffset)
			{
				if (atlas._glyphs[glyphOffset]._glyphIndex == glyphIndex)
				{
					glyph = &atlas._glyphs[glyphOffset];
					break;
				}
			}
			if (glyph == nullptr)
				return false;

			const UIGlyphAtlasRect& rect = glyph->_atlasRect;
			if (rect._x > atlas._width || rect._y > atlas._height
				|| rect._width > atlas._width - rect._x || rect._height > atlas._height - rect._y
				|| (rect._width == 0) != (rect._height == 0))
				return false;

			if (rect._width != 0)
			{
				UIMsdfDrawArgument argument;
				argument._rect = float4(penX + glyph->_left * fontSize, baseline - glyph->_top * fontSize,
					(glyph->_right - glyph->_left) * fontSize, (glyph->_top - glyph->_bottom) * fontSize);
				argument._uvRect = float4(static_cast<float>(rect._x) / atlas._width, static_cast<float>(rect._y) / atlas._height,
					static_cast<float>(rect._width) / atlas._width, static_cast<float>(rect._height) / atlas._height);
				argument._color = color;
				result.push_back(argument);
			}
			penX += advance * scale;
		}
		arguments = keyh::move(result);
		return true;
	}

	UIRenderer::UITextBatch* UIRenderer::getTextBatch(const UIFontData* font)
	{
		for (const Ptr<UITextBatch>& batch : _textBatches)
		{
			if (batch->_font == font)
				return batch.get();
		}
		Ptr<UITextBatch> batch = makePtr<UITextBatch>(_rhiDevice, _uploadManager, font);
		UITextBatch* result = batch.get();
		_textBatches.push_back(keyh::move(batch));
		return result;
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

		const sRGB& textColor = renderData._textColor;
		if (appendText(renderData._font.c_str(), elementData->getText(), float2(rect._x, rect._y),
			renderData._textSize, float4(static_cast<float>(textColor._r) / 255.0f,
				static_cast<float>(textColor._g) / 255.0f, static_cast<float>(textColor._b) / 255.0f,
				static_cast<float>(textColor._a) / 255.0f)) == false)
			return false;
		for (const UIViewElementData* child : elementData->getChildren())
		{
			if (child == nullptr || appendViewElementData(child) == false)
				return false;
		}
		return true;
	}

	bool UIRenderer::appendText(const char* fontName, const StaticStringA& text,
		const float2& origin, float fontSize, const float4& color)
	{
		if (text.length() == 0)
			return true;
		const FlyweightStringA fontKey(fontName);
		const UIFontData* font = _fontManager != nullptr ? _fontManager->getFont(fontKey) : nullptr;
		if (font == nullptr)
		{
			KEYH_ASSERT_DEV_ARGS(false, "UI font [%s] was not registered or the font manager failed to initialize.", fontName);
			return false;
		}
		if (font->getTexture().isReady() == false || _samplerIndex == kInvalidUint32)
		{
			KEYH_ASSERT_DEV_ARGS(false, "UI font [%s] requires a completed atlas upload and a valid sampler.", fontName);
			return false;
		}

		Vector<UIMsdfDrawArgument> glyphs;
		if (buildLayout(*font, font->getAtlas(), text, origin, fontSize, color, glyphs) == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Text layout failed for UI font [%s]. Check the text and registered code point ranges.", fontName);
			return false;
		}
		UITextBatch* batch = getTextBatch(font);
		if (glyphs.size() > kMaxUIMsdfGlyphCount - batch->_arguments.size())
			return false;
		for (const UIMsdfDrawArgument& glyph : glyphs)
			batch->_arguments.push_back(glyph);
		return true;
	}
}
