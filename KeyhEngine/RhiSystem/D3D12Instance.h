#pragma once
#include "IRhiInstance.h"

namespace keyh
{
	class D3D12Instance : public IRhiInstance
	{
	public:
		D3D12Instance() = default;
		virtual ~D3D12Instance() override = default;

	public:
		virtual bool					initialize() override;

	public:
		virtual uint32					getAdapterCount() const override;
		virtual const RhiAdapterInfo*	getAdapterInfo(uint32 adapterIndex) const override;

	public:
		virtual Ptr<IRhiDevice>			createDevice(uint32 adapterIndex) override;

	private:
		Microsoft::WRL::ComPtr<IDXGIFactory7>			_factory;
		Vector<Microsoft::WRL::ComPtr<IDXGIAdapter4>>	_adapters;
		Vector<RhiAdapterInfo>							_adapterInfos;
	};
}
