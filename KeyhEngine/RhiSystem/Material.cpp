#include "RhiSystemPch.h"
#include "Material.h"
#include "MaterialData.h"
#include "IRhiBindlessHandle.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(Material)

	Material::~Material() = default;

	bool Material::isParameterCompatible(const MaterialParameter* parameter) const
	{
		if (parameter == nullptr || parameter->isValid() == false)
			return false;

		if (_materialData == nullptr)
			return true;

		if (parameter->getGpuData() == nullptr)
			return false;

		const MaterialParameterViews& parameterViews = _materialData->getParameterViews();
		const MaterialParameterViews::ConstFindResult findResult = parameterViews.find(parameter->getName());
		if (findResult.isFound() == false)
			return false;

		const MaterialParameterType parameterType = parameter->getType();
		const MaterialParameterView& parameterView = *findResult.value();
		if (parameterView.getParameterType() != parameterType)
			return false;

		const size_t size = _materialData->getTemplateMemoryBlock().size();
		const size_t offset = parameterView.getOffset();
		return offset <= size && getParamTypeGpuMemorySize(parameterType) <= size - offset;
	}

	bool Material::isBitFlagCompatible(const FlyweightStringA& bitFlagName) const
	{
		if (bitFlagName == FlyweightStringA::Empty)
			return false;

		if (_materialData == nullptr)
			return true;

		const MaterialBitFlagViews& bitFlagViews = _materialData->getBitFlagViews();
		const MaterialBitFlagViews::ConstFindResult findResult = bitFlagViews.find(bitFlagName);
		return findResult.isFound() && *findResult.value() / 8 < _materialData->getTemplateMemoryBlock().size();
	}

	uint32 Material::getMaterialIndex() const
	{
		return _materialBindlessBuffer.isValid()
			? _materialBindlessBuffer.getResourceView()->getBindlessDescriptorIndex() : kInvalidUint32;
	}

	void Material::updateMaterialParameter(Ptr<MaterialParameter> parameter)
	{
		if (isParameterCompatible(parameter.get()) == false)
			return;

		for (size_t index = _parameters.size(); index > 0; --index)
		{
			MaterialParameter* existing = _parameters[index - 1];
			if (existing != nullptr && existing->getName() == parameter->getName())
			{
				existing->updateValue(parameter.get());
				_cpuDataDirty = true;
				return;
			}
		}

		_parameters.push_back(keyh::move(parameter));
		_cpuDataDirty = true;
		return;
	}

	void Material::updateMaterialBitFlag(const FlyweightStringA& bitFlagName, bool value)
	{
		if (isBitFlagCompatible(bitFlagName) == false)
			return;

		for (size_t index = _bitFlags.size(); index > 0; --index)
		{
			MaterialBitFlag& flag = _bitFlags[index - 1];
			if (flag._name == bitFlagName)
			{
				flag._value = value;
				_cpuDataDirty = true;
				return;
			}
		}

		MaterialBitFlag flag;
		flag._name = bitFlagName;
		flag._value = value;
		_bitFlags.push_back(keyh::move(flag));
		_cpuDataDirty = true;
		return;
	}

	void Material::resetMaterialParameter(const FlyweightStringA& parameterName)
	{
		for (size_t index = _parameters.size(); index > 0; --index)
		{
			const MaterialParameter* parameter = _parameters[index - 1];
			if (parameter == nullptr || parameter->getName() == parameterName)
				_parameters.erase(index - 1);
		}
		_cpuDataDirty = true;
		return;
	}

	void Material::resetMaterialBitFlag(const FlyweightStringA& bitFlagName)
	{
		for (size_t index = _bitFlags.size(); index > 0; --index)
		{
			if (_bitFlags[index - 1]._name == bitFlagName)
				_bitFlags.erase(index - 1);
		}
		_cpuDataDirty = true;
		return;
	}

	bool Material::updateCpuData(bool forceUpdate)
	{
		if (_cpuDataDirty == false && forceUpdate == false)
			return true;

		if (_materialData == nullptr)
			return true;

		const DynamicDataBuffer<byte>& defaults = _materialData->getTemplateMemoryBlock();
		const size_t size = defaults.size();
		if (size == 0 || size > UINT32_MAX - (kMaterialAlignment - 1))
			return false;

		const size_t alignedSize = MemoryUtil::align(size, kMaterialAlignment);
		_cpuMaterialMemoryBlock.reset();
		_cpuMaterialMemoryBlock.allocate(alignedSize);
		memset(_cpuMaterialMemoryBlock.getBuffer(), 0, alignedSize);
		_cpuMaterialMemoryBlock.writeBytes(defaults.getRawBuffer(), size);

		byte* memory = _cpuMaterialMemoryBlock.getBuffer();
		const MaterialParameterViews& parameterViews = _materialData->getParameterViews();
		const MaterialBitFlagViews& bitFlagViews = _materialData->getBitFlagViews();

		for (const MaterialParameter* parameter : _parameters)
		{
			if (parameter == nullptr)
				continue;
			if (isParameterCompatible(parameter) == false)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Material '%s': parameter '%s' must have a matching layout and resolved GPU data.",
					_materialName.c_str(), parameter->getName().c_str());
				continue;
			}
			const MaterialParameterViews::ConstFindResult findResult = parameterViews.find(parameter->getName());
			memcpy(memory + findResult.value()->getOffset(), parameter->getGpuData(), getParamTypeGpuMemorySize(parameter->getType()));
		}

		for (const MaterialBitFlag& flag : _bitFlags)
		{
			if (isBitFlagCompatible(flag._name) == false)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Material '%s': bit flag '%s' must exist in the base material layout.",
					_materialName.c_str(), flag._name.c_str());
				continue;
			}
			const MaterialBitFlagViews::ConstFindResult findResult = bitFlagViews.find(flag._name);
			const uint32 bit = *findResult.value();
			const byte mask = static_cast<byte>(1 << (bit % 8));
			if (flag._value)
				memory[bit / 8] |= mask;
			else
				memory[bit / 8] &= static_cast<byte>(~mask);
		}
		_cpuDataDirty = false;
		return true;
	}

	bool Material::requestGpuUpload()
	{
		if (_cpuDataDirty || _materialBindlessBuffer.getResource() == nullptr || _cpuMaterialMemoryBlock.size() == 0)
			return false;

		_materialBindlessBuffer.update(_cpuMaterialMemoryBlock.getRawBuffer(), static_cast<uint32>(_cpuMaterialMemoryBlock.size()));
		return true;
	}
}
#include "generated/Material.reflect_generated.cpp.inl"
