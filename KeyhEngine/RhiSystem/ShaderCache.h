#pragma once
namespace keyh
{
	class REFLECTIVE(ShaderBlob)
	{
		friend class RhiPipelineManager;

		KEYH_REFLECT_DECLARE_BODY(ShaderBlob)

	private:
		KEYH_REFLECT_PROPERTY()
			DynamicBuffer<byte> _shaderBlob;

		KEYH_REFLECT_PROPERTY()
			DynamicBuffer<byte> _rootSignatureBlob;

	public:
		const DynamicBuffer<byte>& getShaderBlob() const { return _shaderBlob; }
		const DynamicBuffer<byte>& getRootSignatureBlob() const { return _rootSignatureBlob; }
	};

	class REFLECTIVE(ShaderCache)
	{
		friend class RhiPipelineManager;

		KEYH_REFLECT_DECLARE_BODY(ShaderCache)

	private:
		KEYH_REFLECT_PROPERTY()
			Vector<ShaderBlob> _shaderBlobs;

	public:
		const Vector<ShaderBlob>& getShaderBlobs() const { return _shaderBlobs; }
	};
}


#include "generated/ShaderCache.reflect_generated.inl"
