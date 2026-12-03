#pragma once

namespace keyh
{
	class RhiPipelineResourceLayout;
	using RootSignatureMap = HashMap<FlyweightStringA, Microsoft::WRL::ComPtr<ID3D12RootSignature>>;

	class D3D12RootSignatureManager
	{
	public:
		explicit D3D12RootSignatureManager(ID3D12Device* device);
		~D3D12RootSignatureManager() = default;

		ID3D12RootSignature* getOrCreateRootSignature(
			const FlyweightStringA& layoutName
			, const RhiPipelineResourceLayout& layout
		);

	private:
		ID3D12Device* _device = nullptr;
		RootSignatureMap _rootSignatures;
	};
}
