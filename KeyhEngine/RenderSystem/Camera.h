#pragma once

namespace keyh
{
	class Camera
	{
	public:
		Camera() {};

	public:

	private:
		bool	_usePerspectiveMode = true;
		float	_fov = 90.f;
	};
}