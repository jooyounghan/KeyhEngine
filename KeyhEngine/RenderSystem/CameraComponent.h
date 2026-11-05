#pragma once
#include "IComponent.h"

namespace keyh
{
	class CameraComponent;

	struct CameraTransition
	{
		CameraComponent*	_fromCamera = nullptr;
		CameraComponent*	_toCamera = nullptr;
		float				_transitionDuration = 0.0f;
		float				_elapsedTime = 0.0f;

	public:
		inline bool		isTransitionComplete() const { return _elapsedTime >= _transitionDuration; }
		inline float	getTransitionRatio() const { return (_transitionDuration > 0.0f) ? (_elapsedTime / _transitionDuration) : 1.0f; }
	};

	class CameraComponent : public IComponent
	{
	public:
		CameraComponent() = default;
		virtual ~CameraComponent() = default;

	protected:
		float _fov = 60.0f;
		float _nearPlane = 0.1f;
		float _farPlane = 1000.0f;

	public:
		Matrix getViewMatrix() const;
		Matrix getProjectionMatrix(float aspectRatio) const;
	};
}

