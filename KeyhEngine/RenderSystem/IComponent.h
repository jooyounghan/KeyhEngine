#pragma once

namespace keyh
{
	class IComponent
	{
	public:
		IComponent() = default;
		virtual ~IComponent() = default;

	protected:
		bool _isVisible = true;

	protected:
		AABB	_aabb;
		float3	_position = float3::Zero;
		float3	_rotation = float3::Zero;
		float3  _scale = float3::One;

	public:
		void			addTransition_DEV(float3 position);
		void			addRotation_DEV(float3 rotation);
		const float3&	getRotation_DEV() const;

	protected:
		IComponent*				_parent = nullptr;
		OwnerVector<IComponent> _children;
	};
}

