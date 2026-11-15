#pragma once
#include "IRhiCommandQueue.h"

namespace keyh
{
	class D3D12CommandQueue : public IRhiCommandQueue
	{
	public:
		D3D12CommandQueue(
			ID3D12Device* device
			, ECommandQueueType commandQueueType
		);
		virtual ~D3D12CommandQueue() override = default;

	public:
		virtual void executeCommandLists(
			const IRhiCommandList* const* commandLists
			, uint32 commandListCount
			, IRhiFence* signalFence
			, uint64 signalValue
		) override;

	public:
		inline ID3D12CommandQueue* getNativeCommandQueue() const { return _commandQueue.Get(); }
		inline bool isValid() const { return _commandQueue != nullptr; }

	private:
		Microsoft::WRL::ComPtr<ID3D12CommandQueue> _commandQueue;
	};
}
