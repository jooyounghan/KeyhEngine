#pragma once
namespace keyh
{
	class REFLECTIVE(ShaderBlob)
	{
		friend class RhiPipelineManager;

		KEYH_REFLECT_DECLARE_BODY(ShaderBlob)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY()
			DynamicDataBuffer<byte> _shaderBlob;

		KEYH_REFLECT_PROPERTY()
			DynamicDataBuffer<byte> _rootSignatureBlob;

	public:
		const DynamicDataBuffer<byte>& getShaderBlob() const { return _shaderBlob; }
		const DynamicDataBuffer<byte>& getRootSignatureBlob() const { return _rootSignatureBlob; }
	};

	class REFLECTIVE(ShaderCache)
	{
		friend class RhiPipelineManager;

		KEYH_REFLECT_DECLARE_BODY(ShaderCache)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY()
			Vector<ShaderBlob> _shaderBlobs;

	public:
		const Vector<ShaderBlob>& getShaderBlobs() const { return _shaderBlobs; }
	};
}


#include "generated/ShaderCache.reflect_generated.inl"
