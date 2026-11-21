#include "RenderSystemPch.h"
#include "EffectRenderContext.h"

namespace keyh
{
	EffectRenderContext::EffectRenderContext(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
	)
		: _rhiDevice(rhiDevice)
		, _uploadManager(uploadManager)
	{
		RhiBufferDesc bufferDesc;
		bufferDesc._dimension = EResourceDimension::Buffer;
		bufferDesc._width = sizeof(GpuEmitterData);

		_emitterBuffer = rhiDevice->createBuffer(bufferDesc, EHeapType::Default);
		_emitterBufferBindlessHandle = rhiDevice->createBufferBindlessHandle(_emitterBuffer.get());
		_uploadTicket = uploadManager->requestBufferUpload(
			_emitterBuffer.get()
			, nullptr
			, bufferDesc._width
		);
	}
}
