#pragma once
#include "RhiAsyncUploadResource.h"

namespace keyh
{
	class CameraComponent;

	class SceneRenderer
	{
	public:
		SceneRenderer() = default;
		~SceneRenderer();

	protected:
		struct SceneConstants
		{
			Matrix _viewMatrix;
			Matrix _projectionMatrix;
			Matrix _viewProjectionInverseMatrix;
			Matrix _viewProjectionMatrix;
		} _sceneConstants;

	public:
		void initialize(IRhiDevice* rhiDevice, RhiUploadManager* uploadManager);
		void update(const float deltaTime);
		inline bool isReady() const { return _sceneConstantBuffer.isValid(); }

	protected:
		RhiAsyncBindlessBuffer		_sceneConstantBuffer;

	protected:
		CameraComponent* _focusCameraComponent = nullptr;

	public:
		inline void setFocusCameraComponent(CameraComponent* cameraComponent) { _focusCameraComponent = cameraComponent; }
		inline CameraComponent* getFocusCameraComponent() const { return _focusCameraComponent; }

	protected:
		void  updateSceneConstants();
	};
}

