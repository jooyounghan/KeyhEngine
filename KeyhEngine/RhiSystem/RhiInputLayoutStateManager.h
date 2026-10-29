#pragma once
#include "IReflectObjectManager.h"
#include "RhiEnum.h"

namespace keyh
{
	KEYH_REFLECT_ENUM
	enum class EVertexInputRate : uint8
	{
		PerVertex,
		PerInstance,
		Count
	};

	struct REFLECTIVE(RhiInputBinding)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiInputBinding)

		KEYH_REFLECT_PROPERTY(PropertyName = "Binding")
		uint32            _binding          = 0;

		KEYH_REFLECT_PROPERTY(PropertyName = "Stride")
		uint32            _strideInBytes    = 0;

		KEYH_REFLECT_PROPERTY(PropertyName = "InputRate")
		EVertexInputRate  _inputRate        = EVertexInputRate::PerVertex;

		KEYH_REFLECT_PROPERTY(PropertyName = "InstanceStepRate")
		uint32            _instanceStepRate = 1;
	};

	struct REFLECTIVE(RhiInputAttribute)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiInputAttribute)

		KEYH_REFLECT_PROPERTY(PropertyName = "SemanticName")
		FlyweightStringA _semanticName = FlyweightStringA::Empty;

		KEYH_REFLECT_PROPERTY(PropertyName = "SemanticIndex")
		uint32          _semanticIndex  = 0;

		KEYH_REFLECT_PROPERTY(PropertyName = "Location")
		uint32          _location       = 0;

		KEYH_REFLECT_PROPERTY(PropertyName = "Binding")
		uint32          _binding        = 0;

		KEYH_REFLECT_PROPERTY(PropertyName = "Format")
		EResourceFormat _format         = EResourceFormat::Unknown;

		KEYH_REFLECT_PROPERTY(PropertyName = "Offset")
		uint32          _offsetInBytes  = 0;
	};

	struct REFLECTIVE(RhiInputLayoutState)
	{
		KEYH_REFLECT_DECLARE_BODY(RhiInputLayoutState)

		KEYH_REFLECT_PROPERTY(PropertyName = "Bindings")
		Vector<RhiInputBinding> _bindings;
		
		KEYH_REFLECT_PROPERTY(PropertyName = "Attributes")
		Vector<RhiInputAttribute> _attributes;
	};

	using InputLayoutStateMap = HashMap<FlyweightStringA, Ptr<RhiInputLayoutState>>;
	class REFLECTIVE(InputLayoutStateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(InputLayoutStateRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "InputLayoutStates")
		InputLayoutStateMap _inputLayoutStates;

	public:
		void mergeToInputLayoutStateMap(InputLayoutStateMap& inputLayoutStates);
	};

	class RhiInputLayoutStateManager : public IReflectObjectManager
	{
	public:
		explicit RhiInputLayoutStateManager(const Vector<StaticStringA>& inputLayoutStateDirectories);
		~RhiInputLayoutStateManager() override = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const RhiInputLayoutState* getInputLayoutState(const FlyweightStringA& stateName) const;

	private:
		InputLayoutStateMap _inputLayoutStates;
	};
}

#include "generated/RhiInputLayoutStateManager.reflect_generated.inl"
