#include "RenderSystemPch.h"
#include "EmitterData.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(EmitterSpawnData);
	KEYH_REFLECT_DEFINE_BODY(EmitterData);

	EmitterData::~EmitterData()
	{}
}
#include "generated/EmitterData.reflect_generated.cpp.inl"
