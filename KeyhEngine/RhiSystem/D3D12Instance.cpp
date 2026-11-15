#include "RhiSystemPch.h"
#include "D3D12Instance.h"
#include "D3D12Device.h"

namespace keyh
{
	bool D3D12Instance::initialize()
	{
		if (_factory)
			return true;

		UINT dxgiFactoryFlags = 0;
#ifdef KEYH_DEBUG
		Microsoft::WRL::ComPtr<ID3D12Debug> debugController;
		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
		{
			debugController->EnableDebugLayer();
		}
		dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
#endif

		HRESULT hr = CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&_factory));
		if (FAILED(hr))
		{
			KEYH_ASSERT(false, "Failed to create DXGI Factory.");
			return false;
		}

		Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
		UINT adapterIndex = 0;
		while (true)
		{
			const HRESULT enumerateResult = _factory->EnumAdapters1(adapterIndex, &adapter);
			if (enumerateResult == DXGI_ERROR_NOT_FOUND)
				break;
			if (FAILED(enumerateResult))
			{
				KEYH_ASSERT_ARGS(false, "Failed to enumerate DXGI adapters. HRESULT: 0x%X", enumerateResult);
				return false;
			}

			Microsoft::WRL::ComPtr<IDXGIAdapter4> adapter4;
			if (SUCCEEDED(adapter.As(&adapter4)))
			{
				DXGI_ADAPTER_DESC1 desc = {};
				if (FAILED(adapter4->GetDesc1(&desc)))
				{
					adapter.Reset();
					++adapterIndex;
					continue;
				}

				RhiAdapterInfo info;
				info.description = desc.Description;
				info.dedicatedVideoMemory = desc.DedicatedVideoMemory;
				info.dedicatedSystemMemory = desc.DedicatedSystemMemory;
				info.sharedSystemMemory = desc.SharedSystemMemory;
				info.vendorId = desc.VendorId;
				info.deviceId = desc.DeviceId;
				info.isSoftware = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
				_adapters.push_back(adapter4);
				_adapterInfos.push_back(info);
			}
			adapter.Reset();
			++adapterIndex;
		}

		return true;
	}

	uint32 D3D12Instance::getAdapterCount() const
	{
		return static_cast<uint32>(_adapters.size());
	}

	const RhiAdapterInfo* D3D12Instance::getAdapterInfo(uint32 adapterIndex) const
	{
		if (adapterIndex >= _adapterInfos.size())
			return nullptr;
		return &_adapterInfos[adapterIndex];
	}

	Ptr<IRhiDevice> D3D12Instance::createDevice(uint32 adapterIndex)
	{
		if (adapterIndex >= _adapters.size())
		{
			KEYH_ASSERT(false, "D3D12 adapter index must refer to an enumerated adapter. Initialize the instance first.");
			return nullptr;
		}

		Ptr<IRhiDevice> device = makePtr<IRhiDevice, D3D12Device>(_adapters[adapterIndex]);
		if (device == nullptr || device->initialize() == false)
			return nullptr;
		return device;
	}
#pragma endregion
}
