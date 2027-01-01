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
		const UILayoutRect& rect, const UIRenderData& renderData, const float4& color, Vector<UIMsdfDrawArgument>& arguments)
	{
		if (atlas._width == 0 || atlas._height == 0 || text.length() > kInvalidUint32)
			return false;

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

		uint32 previousStyleEnd = 0;
		for (size_t styleIndex = 0; styleIndex < renderData._textStyles.size(); ++styleIndex)
		{
			const UITextStyleRun& style = renderData._textStyles[styleIndex];
			if (style._length == 0 || style._start > codePoints.size() || style._length > codePoints.size() - style._start
				|| !(style._size >= 0.0f && style._size <= FLT_MAX)
				|| (styleIndex != 0 && style._start < previousStyleEnd))
				return false;

			previousStyleEnd = style._start + style._length;
		}

		const float fontSize = renderData._textSize;
		if (font.getMetrics()._unitsPerEm == 0 || !(fontSize > 0.0f && fontSize <= FLT_MAX)) 
			return false;

		const float scale = fontSize / static_cast<float>(font.getMetrics()._unitsPerEm);
		const float lineHeight = (font.getMetrics()._ascent + font.getMetrics()._descent + font.getMetrics()._lineGap) * scale;
		if (!(lineHeight > 0.0f)) 
			return false;

		Vector<UIMsdfDrawArgument> result;
		Vector<float> lineWidths;
		Vector<float> lineHeights;
		Vector<uint32> lineStarts;
		Vector<uint32> lineEnds;
		float lineWidth = 0.0f;
		float currentLineHeight = lineHeight;
		uint32 lineStart = 0;
		uint32 index = 0;

		while (index <= codePoints.size())
		{
			if (index < codePoints.size() && codePoints[index] == '\r') { ++index; continue; }
			if (index == codePoints.size() || codePoints[index] == '\n')
			{
				lineStarts.push_back(lineStart); lineEnds.push_back(index); lineWidths.push_back(lineWidth); lineHeights.push_back(currentLineHeight);
				lineStart = index + 1; lineWidth = 0.0f; currentLineHeight = lineHeight; ++index; continue;
			}

			uint16 glyphIndex = 0; float advance = 0.0f;
			if (font.getGlyphMetrics(codePoints[index], glyphIndex, advance) == false) 
				return false;

			float glyphSize = fontSize;
			for (const UITextStyleRun& style : renderData._textStyles)
			{
				if (index >= style._start 
					&& index - style._start < style._length 
					&& style._size > 0.0f
				) 
				{ 
					glyphSize = style._size; 
					break; 
				}
			}

			const float glyphWidth = advance * glyphSize / static_cast<float>(font.getMetrics()._unitsPerEm);
			const float styledLineHeight = lineHeight * glyphSize / fontSize;
			if (styledLineHeight > currentLineHeight) 
				currentLineHeight = styledLineHeight;

			if (renderData._textWrap != EUITextWrap::None 
				&& rect._width > 0.0f && lineWidth > 0.0f 
				&& lineWidth + glyphWidth > rect._width
			)
			{
				uint32 breakIndex = index;
				float breakWidth = lineWidth;
				if (renderData._textWrap == EUITextWrap::Word)
				{
					uint32 scan = index;
					while (scan > lineStart)
					{
						--scan;
						if (codePoints[scan] == ' ' || codePoints[scan] == '\t')
						{
							breakIndex = scan;
						breakWidth = 0.0f;
						for (uint32 widthIndex = lineStart; widthIndex < breakIndex; ++widthIndex)
						{
							uint16 ignoredGlyph = 0; 
							float previousAdvance = 0.0f; 
							float previousSize = fontSize; 
							if (font.getGlyphMetrics(codePoints[widthIndex], ignoredGlyph, previousAdvance) == false) 
								return false; 
							
							for (const UITextStyleRun& style : renderData._textStyles) 
							{
								if (widthIndex >= style._start 
									&& widthIndex - style._start < style._length 
									&& style._size > 0.0f
								)
								{ 
									previousSize = style._size;
									break;
								}
							}
							breakWidth += previousAdvance * previousSize / static_cast<float>(font.getMetrics()._unitsPerEm); 
							}
							break;
						}
					}
				}

				lineStarts.push_back(lineStart); lineEnds.push_back(breakIndex); lineWidths.push_back(breakWidth); lineHeights.push_back(currentLineHeight);
				lineStart = breakIndex < index ? breakIndex + 1 : index;
				index = lineStart;
				lineWidth = 0.0f;
				currentLineHeight = lineHeight;
				continue;
			}
			lineWidth += glyphWidth;
			++index;
		}

		float blockHeight = 0.0f;
		for (float height : lineHeights) 
			blockHeight += height;

		float firstY = rect._y;
		if (renderData._verticalAlignment == EUITextVerticalAlignment::Center) 
			firstY += (rect._height - blockHeight) * 0.5f;
		else if (renderData._verticalAlignment == EUITextVerticalAlignment::Bottom) 
			firstY += rect._height - blockHeight;

		float lineTop = firstY;

		for (size_t line = 0; line < lineStarts.size(); ++line)
		{
			float penX = rect._x;
			if (renderData._horizontalAlignment == EUITextHorizontalAlignment::Center) 
				penX += (rect._width - lineWidths[line]) * 0.5f;
			else if (renderData._horizontalAlignment == EUITextHorizontalAlignment::Right) 
				penX += rect._width - lineWidths[line];

			const float baseline = lineTop + font.getMetrics()._ascent * scale;
			for (uint32 index = lineStarts[line]; index < lineEnds[line]; ++index)
			{
				uint16 glyphIndex = 0; float advance = 0.0f;
				if (font.getGlyphMetrics(codePoints[index], glyphIndex, advance) == false) 
					return false;

				float glyphSize = fontSize;
				float4 glyphColor = color;
				bool bold = false;
				bool italic = false;
				for (const UITextStyleRun& style : renderData._textStyles)
				{
					if (index < style._start || index - style._start >= style._length) 
						continue;

					if (style._size > 0.0f) 
						glyphSize = style._size;

					glyphColor = float4(static_cast<float>(style._color._r) / 255.0f, static_cast<float>(style._color._g) / 255.0f, static_cast<float>(style._color._b) / 255.0f, static_cast<float>(style._color._a) / 255.0f);
					bold = style._bold; italic = style._italic;
					break;
				}

				const UIMsdfGlyph* glyph = nullptr;
				for (size_t offset = 0; offset < atlas._glyphs.size(); ++offset)
				{
					if (atlas._glyphs[offset]._glyphIndex == glyphIndex) 
					{
						glyph = &atlas._glyphs[offset]; 
						break; 
					}
				}

				if (glyph == nullptr) 
					return false;

				const UIGlyphAtlasRect& glyphRect = glyph->_atlasRect;
				if (glyphRect._x > atlas._width || glyphRect._y > atlas._height || glyphRect._width > atlas._width - glyphRect._x || glyphRect._height > atlas._height - glyphRect._y || ((glyphRect._width == 0) != (glyphRect._height == 0))) 
					return false;

				if (glyphRect._width != 0)
				{
					UIMsdfDrawArgument argument;
					const float glyphX = penX + glyph->_left * glyphSize;
					const float glyphY = baseline - glyph->_top * glyphSize + (fontSize - glyphSize) * 0.8f;
					const float glyphWidth = (glyph->_right - glyph->_left) * glyphSize;
					const float glyphHeight = (glyph->_top - glyph->_bottom) * glyphSize;
					const uint32 sliceCount = italic ? 8 : 1;
					for (uint32 slice = 0; slice < sliceCount; ++slice)
					{
						const float fraction = static_cast<float>(slice) / static_cast<float>(sliceCount);
						const float sliceFraction = 1.0f / static_cast<float>(sliceCount);
						const float shear = italic ? glyphHeight * 0.22f * (1.0f - fraction) : 0.0f;
						UIMsdfDrawArgument argument;
						argument._rect = float4(glyphX + shear, glyphY + glyphHeight * fraction, glyphWidth + (bold ? 0.5f : 0.0f), glyphHeight * sliceFraction + 0.01f);
						argument._uvRect = float4(static_cast<float>(glyphRect._x) / atlas._width, (static_cast<float>(glyphRect._y) + glyphRect._height * fraction) / atlas._height, static_cast<float>(glyphRect._width) / atlas._width, (static_cast<float>(glyphRect._height) * sliceFraction) / atlas._height);
						argument._color = glyphColor; result.push_back(argument);
						if (bold)
						{
							argument._rect[0] += 0.5f;
							result.push_back(argument);
						}
					}
				}
				penX += advance * glyphSize / static_cast<float>(font.getMetrics()._unitsPerEm);
			}
			lineTop += lineHeights[line];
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
		if (root == nullptr)
		{
			KEYH_ASSERT_DEV(false, "UI view data has no root element to render.");
			return false;
		}
		return appendViewElementData(root);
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
		if (appendText(renderData._font.c_str(), elementData->getText(), rect, renderData,
			float4(static_cast<float>(textColor._r) / 255.0f,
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
		const UILayoutRect& rect, const UIRenderData& renderData, const float4& color)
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
		if (buildLayout(*font, font->getAtlas(), text, rect, renderData, color, glyphs) == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Text layout failed for UI font [%s]. Check UTF-8 text, style ranges, font glyph coverage, and layout dimensions.", fontName);
			return false;
		}
		bool hasVisibleText = false;
		for (size_t index = 0; index < text.length(); ++index)
			if (text.c_str()[index] != ' ' && text.c_str()[index] != '\t' && text.c_str()[index] != '\r' && text.c_str()[index] != '\n') { hasVisibleText = true; break; }
		if (glyphs.empty() && hasVisibleText)
		{
			KEYH_ASSERT_DEV_ARGS(false, "UI text for font [%s] produced no drawable glyphs.", fontName);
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
