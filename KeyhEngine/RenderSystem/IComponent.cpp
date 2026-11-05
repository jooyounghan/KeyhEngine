#include "RenderSystemPch.h"
#include "IComponent.h"

namespace keyh
{
	void IComponent::addTransition_DEV(float3 position)
	{
		_position += position;
	}
	
	void IComponent::addRotation_DEV(float3 rotation)
	{
		_rotation += rotation;
	}

	const float3& IComponent::getRotation_DEV() const
	{
		return _rotation;
	}	
}
