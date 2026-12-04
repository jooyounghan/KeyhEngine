#include "RhiSystemPch.h"
#include "IRhiBuffer.h"
#include "D3D12RhiConvert.h"

namespace keyh
{
	uint32 RhiBufferDesc::getStride() const
	{
		ResourceFormatInfoBase resourceFormatInfo = D3D12ResourceFormatInfo::getInfo(_format);
		return resourceFormatInfo._bytesPerPixel;
	}

	IRhiBuffer::IRhiBuffer(const RhiBufferDesc& desc, EHeapType heapType)
		: _desc(desc)
		, _heapType(heapType)
		, _resourceState(desc._resourceStateFlags)
	{}
}
