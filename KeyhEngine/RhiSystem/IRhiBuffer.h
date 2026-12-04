#pragma once
#include "RhiEnum.h"

namespace keyh
{
	struct RhiBufferDesc
	{
		uint32 _width = 1;
		uint32 _height = 1;
		uint32 _depth = 1;
		EResourceFormat _format = EResourceFormat::Unknown;
		EResourceDimension _dimension = EResourceDimension::Unknown;
		EResourceFlag _resourceFlags = EResourceFlag::None;
		EResourceStateFlag _resourceStateFlags = EResourceStateFlag::Common;

		uint32 getStride() const;
	};

	class IRhiBuffer
	{
	public:
		IRhiBuffer(const RhiBufferDesc& desc, EHeapType heapType);
		virtual ~IRhiBuffer() = default;

	public:
		virtual void* map() = 0;
		virtual void unmap() = 0;
		virtual bool isValid() const = 0;

	public:
		inline const RhiBufferDesc& getDesc() const { return _desc; }
		inline EHeapType getHeapType() const { return _heapType; }
		inline EResourceStateFlag getResourceState() const { return _resourceState; }
		inline void setResourceState(EResourceStateFlag state) { _resourceState = state; }

	protected:
		RhiBufferDesc _desc;
		EHeapType _heapType = EHeapType::Default;
		EResourceStateFlag _resourceState = EResourceStateFlag::Common;
	};
}
