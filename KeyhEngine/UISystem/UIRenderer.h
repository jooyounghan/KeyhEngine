#pragma once
#include "UIMsdfData.h"

namespace keyh
{
	class UIFontManager;
	class UIFontResource;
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

	class UIRenderer
	{
	public:
		UIRenderer(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const RhiPipelineManager* pipelineManager
		);

	public:
		bool uploadUIArguments(const Vector<const UIViewData*>& viewDataList);

		// The font must outlive all submitted UI frames.
		void setFontManager(const UIFontManager* fontManager, uint32 samplerIndex);

		// Complete the previous upload before drawing.
		bool draw(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const;

	private:
		StaticArray<UIDrawArgument, kMaxUIQuadCount>	_uiDrawArguments;
		struct UITextBatch
		{
			UITextBatch(IRhiDevice* device, RhiUploadManager* uploadManager, const UIFontResource* font);
			void swapBuffers();

			const UIFontResource* _font = nullptr;
			Vector<UIMsdfDrawArgument> _arguments;
			RhiAsyncBuffer _uploadBuffer;
			RhiAsyncBuffer _drawBuffer;
			uint32 _uploadCount = 0;
			uint32 _renderCount = 0;
		};

		Vector<Ptr<UITextBatch>> _textBatches;
		const UIFontManager* _fontManager = nullptr;
		uint32 _samplerIndex = kInvalidUint32;
	private:
		uint32											_uploadDrawCount = 0;
		uint32											_renderDrawCount = 0;
		RhiAsyncBuffer									_uploadBuffer;
		RhiAsyncBuffer									_drawBuffer;

	public:
		// Call once per frame after the previous upload is submitted and before collecting new data.
		void swapBuffers();

	private:
		// The argument buffer contains UIMsdfDrawArgument entries and must be ready for GPU reads.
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
		UITextBatch* getTextBatch(const UIFontResource* font);
		bool drawQuads(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const;

		bool appendViewData(const UIViewData* viewData);
		bool appendViewElementData(const UIViewElementData* elementData);

	private:
		IRhiDevice*					_rhiDevice = nullptr;
		RhiUploadManager*			_uploadManager = nullptr;
		const RhiPipelineManager*	_pipelineManager = nullptr;
	};
}