#include "RenderSystemPch.h"
#include "SceneRenderer.h"
#include "CameraComponent.h"

namespace keyh
{
	SceneRenderer::~SceneRenderer()
	{
	}

	void SceneRenderer::initialize(IRhiDevice* rhiDevice, RhiUploadManager* uploadManager)
	{
		if (rhiDevice == nullptr || uploadManager == nullptr)
		{
			KEYH_ASSERT(false, "Scene initialization requires an RHI device and upload manager.");
			return;
		}

		RhiBufferDesc sceneConstantBufferDesc;
		sceneConstantBufferDesc._width = sizeof(SceneConstants);
		sceneConstantBufferDesc._dimension = EResourceDimension::Buffer;

		_sceneConstantBuffer = RhiAsyncBindlessBuffer(
			rhiDevice, uploadManager, sceneConstantBufferDesc, &_sceneConstants
		);

		KEYH_ASSERT(_sceneConstantBuffer.getResource() != nullptr && _sceneConstantBuffer.getResourceView() != nullptr,
			"SceneRenderer requires a successfully created scene constant buffer during initialization.");

		if (_focusCameraComponent != nullptr)
			updateSceneConstants();
	}

	void SceneRenderer::update(const float deltaTime)
	{
		updateSceneConstants();
	}

	void SceneRenderer::setFocusCameraComponent(CameraComponent* cameraComponent)
	{
		KEYH_ASSERT(cameraComponent != nullptr, "Set a non-null focus camera before updating scene constants.");
		_focusCameraComponent = cameraComponent;
	}

	void SceneRenderer::updateSceneConstants()
	{
		_sceneConstants._viewMatrix = _focusCameraComponent->getViewMatrix();
		_sceneConstants._projectionMatrix = _focusCameraComponent->getProjectionMatrix(16.0f / 9.0f);
		_sceneConstants._viewProjectionMatrix = _sceneConstants._projectionMatrix * _sceneConstants._viewMatrix;
		_sceneConstants._viewProjectionInverseMatrix = _sceneConstants._viewProjectionMatrix.inverse();

		_sceneConstantBuffer.update(&_sceneConstants, sizeof(SceneConstants));
	}
}
