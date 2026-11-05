#include "RenderSystemPch.h"
#include "CameraComponent.h"
#include "Quaternion.h"

#include <math.h>

namespace keyh
{
	Matrix CameraComponent::getViewMatrix() const
	{
		const Quaternion rotation = Quaternion::fromEuler(_rotation);
		const Matrix cameraTransform = Matrix::compose(_position, rotation, float3::One);
		return cameraTransform.inverse();
	}

	Matrix CameraComponent::getProjectionMatrix(float aspectRatio) const
	{
		if (aspectRatio <= 0.0f)
		{
			KEYH_ASSERT(false, "Camera projection requires a positive aspect ratio.");
			return Matrix::Identity;
		}

		if (!(_fov > 0.0f && _fov < 180.0f) || (_nearPlane > 0.0f == false) || (_farPlane > _nearPlane == false))
		{
			KEYH_ASSERT(false, "Camera projection requires a field of view between 0 and 180 degrees and valid clipping planes.");
			return Matrix::Identity;
		}

		const float fovRadians = MathUtil::degreesToRadians(_fov);
		const float yScale = 1.0f / tanf(fovRadians * 0.5f);
		const float inverseDepthRange = 1.f / (_farPlane - _nearPlane);

		Matrix projection(0.0f);
		projection.at(0, 0) = yScale / aspectRatio;
		projection.at(1, 1) = yScale;
		projection.at(2, 2) = _farPlane * inverseDepthRange;
		projection.at(2, 3) = -(_nearPlane * _farPlane) * inverseDepthRange;
		projection.at(3, 2) = 1.0f;
		return projection;
	}
}
