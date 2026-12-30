#pragma once

namespace keyh
{
	class UIMsdfTexture;
	class UIViewData;
	class UIViewElementData;

	inline constexpr uint32 kMaxUIQuadCount = 4096;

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

		// Complete the previous upload before drawing.
		bool draw(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const;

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
		StaticArray<UIDrawArgument, kMaxUIQuadCount>	_uiDrawArguments;

	private:
		uint32											_uploadDrawCount = 0;
		uint32											_renderDrawCount = 0;
		RhiAsyncBuffer									_uploadBuffer;
		RhiAsyncBuffer									_drawBuffer;

	public:
		// Call once per frame after the previous upload is submitted and before collecting new data.
		void swapBuffers();

	private:
		bool appendViewData(const UIViewData* viewData);
		bool appendViewElementData(const UIViewElementData* elementData);

	private:
		IRhiDevice*					_rhiDevice = nullptr;
		RhiUploadManager*			_uploadManager = nullptr;
		const RhiPipelineManager*	_pipelineManager = nullptr;
	};
}