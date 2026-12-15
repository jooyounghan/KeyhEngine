#pragma once
#include "MaterialEnum.h"

namespace keyh
{
	class REFLECTIVE(MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialParameter)

	public:
		virtual ~MaterialParameter() = default;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Name")
		FlyweightStringA _name;

	public:
		inline const FlyweightStringA& getName() const { return _name; }
		inline bool isValid() const { return _name != FlyweightStringA::Empty; }

	protected:
		inline void setName(const FlyweightStringA & name) { _name = name; }

	public:
		virtual MaterialParameterType getType() const = 0;
		virtual const void* getGpuData() const = 0;
		void updateValue(const MaterialParameter* parameter);

	protected:
		virtual void copyValue(const MaterialParameter& parameter) = 0;

	public:
		static Ptr<MaterialParameter> createInt(const FlyweightStringA& name, int32 value);
		static Ptr<MaterialParameter> createInt2(const FlyweightStringA& name, const int2& value);
		static Ptr<MaterialParameter> createFloat(const FlyweightStringA& name, float value);
		static Ptr<MaterialParameter> createFloat2(const FlyweightStringA& name, const float2& value);
		static Ptr<MaterialParameter> createFloat3(const FlyweightStringA& name, const float3& value);
		static Ptr<MaterialParameter> createFloat4(const FlyweightStringA& name, const float4& value);
		static Ptr<MaterialParameter> createTexturePath(const FlyweightStringA& name, const StaticStringA& path);
	};

	class REFLECTIVE_DERIVED(MaterialIntParameter, MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(MaterialIntParameter)

	public:
		MaterialIntParameter(const FlyweightStringA& name, int32 value);

	public:
		virtual MaterialParameterType getType() const override { return MaterialParameterType::Int; }
		virtual const void* getGpuData() const override { return &_value; }

	protected:
		virtual void copyValue(const MaterialParameter& parameter) override;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		int32 _value = 0;
	};

	class REFLECTIVE_DERIVED(MaterialInt2Parameter, MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(MaterialInt2Parameter)

	public:
		MaterialInt2Parameter(const FlyweightStringA& name, const int2& value);

	public:
		virtual MaterialParameterType getType() const override { return MaterialParameterType::Int2; }
		virtual const void* getGpuData() const override { return &_value; }

	protected:
		virtual void copyValue(const MaterialParameter& parameter) override;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		int2 _value = int2(0);
	};

	class REFLECTIVE_DERIVED(MaterialFloatParameter, MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(MaterialFloatParameter)

	public:
		MaterialFloatParameter(const FlyweightStringA& name, float value);

	public:
		virtual MaterialParameterType getType() const override { return MaterialParameterType::Float; }
		virtual const void* getGpuData() const override { return &_value; }

	protected:
		virtual void copyValue(const MaterialParameter& parameter) override;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		float _value = 0.f;
	};

	class REFLECTIVE_DERIVED(MaterialFloat2Parameter, MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(MaterialFloat2Parameter)

	public:
		MaterialFloat2Parameter(const FlyweightStringA& name, const float2& value);

	public:
		virtual MaterialParameterType getType() const override { return MaterialParameterType::Float2; }
		virtual const void* getGpuData() const override { return &_value; }

	protected:
		virtual void copyValue(const MaterialParameter& parameter) override;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		float2 _value = float2(0.f);
	};

	class REFLECTIVE_DERIVED(MaterialFloat3Parameter, MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(MaterialFloat3Parameter)

	public:
		MaterialFloat3Parameter(const FlyweightStringA& name, const float3& value);

	public:
		virtual MaterialParameterType getType() const override { return MaterialParameterType::Float3; }
		virtual const void* getGpuData() const override { return &_value; }

	protected:
		virtual void copyValue(const MaterialParameter& parameter) override;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		float3 _value = float3(0.f);
	};

	class REFLECTIVE_DERIVED(MaterialFloat4Parameter, MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(MaterialFloat4Parameter)

	public:
		MaterialFloat4Parameter(const FlyweightStringA& name, const float4& value);

	public:
		virtual MaterialParameterType getType() const override { return MaterialParameterType::Float4; }
		virtual const void* getGpuData() const override { return &_value; }

	protected:
		virtual void copyValue(const MaterialParameter& parameter) override;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		float4 _value = float4(0.f);
	};

	class REFLECTIVE_DERIVED(MaterialTexturePathParameter, MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_DERIVED_BODY(MaterialTexturePathParameter)

	public:
		MaterialTexturePathParameter(const FlyweightStringA& name, const StaticStringA& path);

	public:
		virtual MaterialParameterType getType() const override { return MaterialParameterType::ReferencedPath_Texture; }
		virtual const void* getGpuData() const override { return nullptr; }

	protected:
		virtual void copyValue(const MaterialParameter& parameter) override;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		StaticStringA _value;
	};

	class REFLECTIVE(MaterialBitFlag)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialBitFlag)
		friend class Material;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Name")
		FlyweightStringA _name;
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		bool _value = false;
	};
}
#include "generated/MaterialParameter.reflect_generated.inl"
