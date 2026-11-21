#pragma once
#include "EffectConstants.h"

namespace keyh
{
	class EffectRenderContext
	{
	public:
		EffectRenderContext(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
		);
		~EffectRenderContext() = default;

	private:
		RhiUploadTicket _uploadTicket;

	private:
		Ptr<IRhiBuffer> _emitterBuffer;
		Ptr<IRhiBindlessHandle> _emitterBufferBindlessHandle;

	private:
		IRhiDevice*			_rhiDevice = nullptr;
		RhiUploadManager*	_uploadManager = nullptr;





	};
}

