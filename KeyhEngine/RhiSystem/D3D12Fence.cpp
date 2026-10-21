#include "RhiSystemPch.h"
#include "D3D12Device.h"
#include "D3D12Fence.h"

namespace keyh
{
	D3D12Fence::D3D12Fence(D3D12Device* device, const RhiFenceDesc& desc)
		: IRhiFence(desc)
		, _targetValue(desc._initialValue)
	{
		if (device == nullptr || device->getNativeDevice() == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device is required to create a fence.");
			return;
		}

		const HRESULT hr = device->getNativeDevice()->CreateFence(desc._initialValue, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&_fence));
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 fence. HRESULT: 0x%X", hr);
			return;
		}

		_event = ::CreateEvent(nullptr, FALSE, FALSE, nullptr);
		if (_event == nullptr)
		{
			KEYH_ASSERT(false, "Failed to create D3D12 fence event.");
			_fence.Reset();
		}
	}

	D3D12Fence::~D3D12Fence()
	{
		if (_event != nullptr)
		{
			::CloseHandle(_event);
			_event = nullptr;
		}
	}

	void D3D12Fence::setTargetValue(uint64 value)
	{
		_targetValue = value;
	}

	void D3D12Fence::signalFromCpu(uint64 value)
	{
		if (_fence == nullptr)
		{
			return;
		}

		const HRESULT hr = _fence->Signal(value);
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to signal D3D12 fence. HRESULT: 0x%X", hr);
			return;
		}

		_targetValue = value;
	}

	void D3D12Fence::waitForSignal(uint64 timeoutInNanoseconds)
	{
		if (_fence == nullptr)
		{
			return;
		}

		if (getCompletedValue() >= _targetValue)
		{
			return;
		}

		const HRESULT hr = _fence->SetEventOnCompletion(_targetValue, _event);
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to register D3D12 fence completion event. HRESULT: 0x%X", hr);
			return;
		}

		DWORD timeoutInMilliseconds = INFINITE;
		if (timeoutInNanoseconds != kInvalidUint64)
		{
			const uint64 timeoutInMilliseconds64 = (timeoutInNanoseconds + 999999ULL) / 1000000ULL;
			timeoutInMilliseconds = timeoutInMilliseconds64 >= static_cast<uint64>(INFINITE)
				? INFINITE
				: static_cast<DWORD>(timeoutInMilliseconds64);
		}

		const DWORD waitResult = ::WaitForSingleObject(_event, timeoutInMilliseconds);
		KEYH_ASSERT_ARGS(waitResult == WAIT_OBJECT_0, "Failed to wait for D3D12 fence signal. Result: 0x%X", waitResult);
	}

	uint64 D3D12Fence::getCompletedValue() const
	{
		return _fence != nullptr ? _fence->GetCompletedValue() : 0;
	}
}
