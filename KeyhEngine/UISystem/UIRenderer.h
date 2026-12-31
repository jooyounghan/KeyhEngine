#pragma once
#include "UIMsdfData.h"

namespace keyh
{
	class UIFontManager;
	class UIFontData;
	class UIMsdfTexture;
	class UIViewData;
	class UIViewElementData;

	inline constexpr uint32 kMaxUIQuadCount = 4096;
	inline constexpr uint32 kMaxUIMsdfGlyphCount = 4096;

	struct UIDrawArgument
	{
		float4 _rect = float4::Zero;
		float4 _color = float4::Zero;
	};
	KEYH_STATIC_ASSERT(sizeof(UIDrawArgument) == sizeof(float4) * 2, "UI draw arguments must match the shader layout.");

	struct UIMsdfDrawArgument
	{
		float4 _rect = float4::Zero;
		float4 _uvRect = float4::Zero;
		float4 _color = float4::Zero;
	};
	KEYH_STATIC_ASSERT(sizeof(UIMsdfDrawArgument) == sizeof(float4) * 3, "MSDF draw arguments must match the shader layout.");

	class UIRenderer
	{
	public:
		UIRenderer(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const RhiPipelineManager* pipelineManager
			, const UIFontManager* fontManager
			, uint32 samplerIndex
		);

	private:
		struct UITextBatch
		{
			UITextBatch(IRhiDevice* device, RhiUploadManager* uploadManager, const UIFontData* font);
			void swapBuffers();

			const UIFontData*			_font = nullptr;
			Vector<UIMsdfDrawArgument>	_arguments;
			RhiAsyncBuffer				_uploadBuffer;
			RhiAsyncBuffer				_drawBuffer;
			uint32						_uploadCount = 0;
			uint32						_renderCount = 0;
		};

	private:
		Vector<Ptr<UITextBatch>> _textBatches;

	private:
		StaticArray<UIDrawArgument, kMaxUIQuadCount>	_uiDrawArguments;

	private:
		uint32			_uploadDrawCount = 0;
		uint32			_renderDrawCount = 0;
		RhiAsyncBuffer	_uploadBuffer;
		RhiAsyncBuffer	_drawBuffer;

	public:
		bool uploadUIArguments(const Vector<const UIViewData*>& viewDataList);

		// Complete the previous upload before drawing.
		bool draw(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const;

	public:
		// Call once per frame after the previous upload is submitted and before collecting new data.
		void swapBuffers();

	private:
		bool drawQuads(
			IRhiCommandList* commandList
			, float viewportWidth
			, float viewportHeight
		) const;

		bool drawMsdf(
			IRhiCommandList* commandList
			, IRhiBuffer* arguments
			, uint32 count
			, const UIMsdfTexture& texture
			, uint32 samplerIndex
			, float viewportWidth
			, float viewportHeight
		) const;

	private:
		static bool buildLayout(const UIFontData& font, const UIMsdfAtlas& atlas, const StaticStringA& text,
			const float2& origin, float fontSize, const float4& color, Vector<UIMsdfDrawArgument>& arguments);
		static bool buildLayout(const UIFontData& font, const UIMsdfAtlas& atlas, const uint32* codePoints,
			size_t length, const float2& origin, float fontSize, const float4& color,
			Vector<UIMsdfDrawArgument>& arguments);

	private:
		UITextBatch* getTextBatch(const UIFontData* font);

	private:
		bool appendViewData(const UIViewData* viewData);
		bool appendViewElementData(const UIViewElementData* elementData);
		bool appendText(
			const char* fontName
			, const StaticStringA& text
			, const float2& origin
			, float fontSize
			, const float4& color
		);

	private:
		IRhiDevice*					_rhiDevice = nullptr;
		RhiUploadManager*			_uploadManager = nullptr;
		const RhiPipelineManager*	_pipelineManager = nullptr;
		const UIFontManager*		_fontManager = nullptr;
		uint32						_samplerIndex = kInvalidUint32;
	};
}
