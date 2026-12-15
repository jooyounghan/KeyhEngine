#include "RhiSystemPch.h"
#include "Material.h"
#include "MaterialParameterView.h"
#include "MaterialData.h"
#include "IRhiBindlessHandle.h"
#include <cstdio>

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(Material)

	bool Material::isParameterCompatible(const MaterialParameter& parameter) const
	{
		if (parameter._name == FlyweightStringA::Empty || parameter.isValid() == false)
			return false;

		if (_materialData == nullptr)
			return true;

		const MaterialParameterViews& parameterViews = _materialData->getParameterViews();
		const MaterialParameterViews::ConstFindResult findResult = parameterViews.find(parameter._name);
		const MaterialParameterView* parameterView = findResult.value();
		if (findResult.isFound() == false || parameterView->getParameterType() != parameter._type)
			return false;

		const size_t size = _materialData->getTemplateMemoryBlock().size();
		const size_t offset = parameterView->getOffset();

		return offset <= size && getParamTypeGpuMemorySize(parameter._type) <= size - offset;
	}

	bool Material::isBitFlagCompatible(const FlyweightStringA& bitFlagName) const
	{
		if (bitFlagName == FlyweightStringA::Empty)
			return false;

		if (_materialData == nullptr)
			return true;

		const MaterialBitFlagViews& bitFlagViews = _materialData->getBitFlagViews();
		const MaterialBitFlagViews::ConstFindResult findResult = bitFlagViews.find(bitFlagName);
		const uint32* bitFlagOffset = findResult.value();

		return findResult.isFound() && (*bitFlagOffset / sizeof(byte) < _materialData->getTemplateMemoryBlock().size());
	}

	uint32 Material::getMaterialIndex() const
	{
		return _materialBindlessBuffer.isValid()
			? _materialBindlessBuffer.getResourceView()->getBindlessDescriptorIndex() : kInvalidUint32;
	}

	bool Material::updateMaterialParameter(const MaterialParameterUpdateDesc& updateDesc)
	{
		if (updateDesc.getData() == nullptr)
			return false;
		MaterialParameter parameter;
		parameter._name = updateDesc.getParameterName();
		parameter._type = updateDesc.getParameterType();
		switch (parameter._type)
		{
		case MaterialParameterType::Int:
		case MaterialParameterType::Int2:
			parameter._intValues.resize(getParamTypeComponentCount(parameter._type));
			memcpy(parameter._intValues.data(), updateDesc.getData(), getParamTypeGpuMemorySize(parameter._type));
			break;
		case MaterialParameterType::Float:
		case MaterialParameterType::Float2:
		case MaterialParameterType::Float3:
		case MaterialParameterType::Float4:
			parameter._floatValues.resize(getParamTypeComponentCount(parameter._type));
			memcpy(parameter._floatValues.data(), updateDesc.getData(), getParamTypeGpuMemorySize(parameter._type));
			break;
		default:
			return false;
		}

		if (isParameterCompatible(parameter) == false)
			return false;

		// Remove any existing parameter with the same name before adding the new one.
		for (size_t index = _parameters.size(); index > 0; --index)
		{
			if (_parameters[index - 1]._name == parameter._name)
				_parameters.erase(index - 1);
		}

		_parameters.push_back(keyh::move(parameter));
		return applyParameters();
	}

	bool Material::updateMaterialBitFlag(const FlyweightStringA& bitFlagName, bool value)
	{
		if (isBitFlagCompatible(bitFlagName) == false)
			return false;

		// Remove any existing bit flag with the same name before adding the new one.
		for (size_t index = _bitFlags.size(); index > 0; --index)
		{
			if (_bitFlags[index - 1]._name == bitFlagName)
				_bitFlags.erase(index - 1);
		}

		MaterialBitFlag flag;
		flag._name = bitFlagName;
		flag._value = value;
		_bitFlags.push_back(keyh::move(flag));

		return applyParameters();
	}

	bool Material::resetMaterialParameter(const FlyweightStringA& parameterName)
	{
		// Remove any existing parameter with the same name before resetting.
		for (size_t index = _parameters.size(); index > 0; --index)
		{
			if (_parameters[index - 1]._name == parameterName)
				_parameters.erase(index - 1);
		}

		return applyParameters();
	}

	bool Material::resetMaterialBitFlag(const FlyweightStringA& bitFlagName)
	{
		for (size_t index = _bitFlags.size(); index > 0; --index)
		{
			if (_bitFlags[index - 1]._name == bitFlagName)
				_bitFlags.erase(index - 1);
		}

		return applyParameters();
	}

	bool Material::rebuildMemoryBlock()
	{
		if (_materialData == nullptr)
			return false;

		// Normalize duplicate overrides before validation: the last entry always wins.
		for (size_t index = _parameters.size(); index > 0; --index)
		{
			for (size_t earlier = index - 1; earlier > 0; --earlier)
			{
				if (_parameters[earlier - 1]._name == _parameters[index - 1]._name)
				{
					_parameters.erase(earlier - 1);
					--index;
				}
			}
		}

		for (size_t index = _bitFlags.size(); index > 0; --index)
		{
			for (size_t earlier = index - 1; earlier > 0; --earlier)
			{
				if (_bitFlags[earlier - 1]._name == _bitFlags[index - 1]._name)
				{
					_bitFlags.erase(earlier - 1);
					--index;
				}
			}
		}

		const DynamicDataBuffer<byte>& defaults = _materialData->getTemplateMemoryBlock();
		const size_t size = defaults.size();
		if (size == 0)
			return false;

		const size_t alignedSize = MemoryUtil::align(size, kMaterialAlignment);
		_cpuMaterialMemoryBlock.reset();
		_cpuMaterialMemoryBlock.allocate(alignedSize);
		memset(_cpuMaterialMemoryBlock.getBuffer(), 0, alignedSize);
		_cpuMaterialMemoryBlock.writeBytes(defaults.getRawBuffer(), size);

		byte* memory = _cpuMaterialMemoryBlock.getBuffer();
		const MaterialParameterViews& materialParameterViews = _materialData->getParameterViews();
		const MaterialBitFlagViews& materialBitFlagViews = _materialData->getBitFlagViews();

		for (const MaterialParameter& parameter : _parameters)
		{
			if (isParameterCompatible(parameter) == false)
			{
				KEYH_ASSERT_DEV("Material '%s': skipping incompatible parameter '%s'.\n", _materialName.c_str(), parameter._name.c_str());
				continue;
			}

			const MaterialParameterViews::ConstFindResult findResult = materialParameterViews.find(parameter._name);
			memcpy(memory + findResult.value()->getOffset(), parameter.getData(), getParamTypeGpuMemorySize(parameter._type));
		}

		for (const MaterialBitFlag& flag : _bitFlags)
		{
			if (isBitFlagCompatible(flag._name) == false)
			{
				KEYH_ASSERT_DEV("Material '%s': skipping unknown bit flag '%s'.\n", _materialName.c_str(), flag._name.c_str());
				continue;
			}
			const MaterialBitFlagViews::ConstFindResult findResult = materialBitFlagViews.find(flag._name);
			const uint32 bit = *findResult.value();
			const byte mask = static_cast<byte>(1 << (bit % 8));
			if (flag._value) memory[bit / 8] |= mask;
			else memory[bit / 8] &= static_cast<byte>(~mask);
		}
		return true;
	}

	bool Material::applyParameters()
	{
		if (_materialData == nullptr)
			return true;

		if (rebuildMemoryBlock() == false)
			return false;

		if (_materialBindlessBuffer.getResource() != nullptr)
		{
			_materialBindlessBuffer.update(
				_cpuMaterialMemoryBlock.getRawBuffer()
				, static_cast<uint32>(_cpuMaterialMemoryBlock.size())
			);
		}

		return true;
	}
}
#include "generated/Material.reflect_generated.cpp.inl"