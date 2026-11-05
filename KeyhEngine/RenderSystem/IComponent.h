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
		AABB _aabb;









	};
}

