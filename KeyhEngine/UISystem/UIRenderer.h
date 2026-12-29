#pragma once

#include "UIDrawCommand.h"
#include "RhiAsyncUploadResource.h"

namespace keyh
{
	class IRhiCommandList;
	class IRhiDevice;
	class RhiPipelineManager;
	class RhiUploadManager;

	class UIRenderer
	{
	public:
		UIRenderer(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const RhiPipelineManager* pipelineManager
		);

	public:
		// Finish previous graphics use before beginning a new frame.
		void beginFrame();
		bool prepare(const UIViewData& viewData);
		// Submit and complete uploads before drawing.
		bool endPrepare();
		bool draw(IRhiCommandList* commandList, float viewportWidth, float viewportHeight) const;

	private:
		UIDrawCommandBuffer _drawData;
		RhiAsyncBuffer _quadBuffer;
		RhiAsyncBuffer _argumentBuffer;
		RhiAsyncBuffer _commandBuffer;
		bool _collecting = false;
		bool _prepared = false;

	private:
		IRhiDevice* _rhiDevice = nullptr;
		RhiUploadManager* _uploadManager = nullptr;
		const RhiPipelineManager* _pipelineManager = nullptr;
	};
}