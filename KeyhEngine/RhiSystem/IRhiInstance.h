#pragma once
#include "IRhiDevice.h"

namespace keyh
{
	class IRhiInstance
	{
	public:
		IRhiInstance() = default;
		virtual ~IRhiInstance() = default;

	public:
		virtual bool					initialize() = 0;

	public:
		virtual uint32					getAdapterCount() const = 0;
		virtual const RhiAdapterInfo*	getAdapterInfo(uint32 adapterIndex) const = 0;

	public:
		virtual Ptr<IRhiDevice>			createDevice(uint32 adapterIndex) = 0;
		Ptr<IRhiDevice>					createHighPerformanceDevice();
	};
}
