#pragma once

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
		void initialize(IRhiDevice* rhiDevice);
		void update(const float deltaTime);

	protected:
		void*						_mappedSceneConstantBufferData = nullptr;
		Ptr<IRhiBuffer>				_sceneConstantBuffer;
		Ptr<IRhiBindlessHandle>		_sceneConstantBufferBindlessHandle;

	protected:
		CameraComponent* _focusCameraComponent = nullptr;

	public:
		inline void setFocusCameraComponent(CameraComponent* cameraComponent) { _focusCameraComponent = cameraComponent; }
		inline CameraComponent* getFocusCameraComponent() const { return _focusCameraComponent; }

	protected:
		void  updateSceneConstants();
	};
}

