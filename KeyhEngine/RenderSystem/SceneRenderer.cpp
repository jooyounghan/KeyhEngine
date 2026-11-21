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

		if (_focusCameraComponent != nullptr)
			updateSceneConstants();
	}

	void SceneRenderer::update(const float deltaTime)
	{
		updateSceneConstants();
	}

	void SceneRenderer::updateSceneConstants()
	{
		if (_focusCameraComponent == nullptr)
		{
			KEYH_ASSERT(false, "Focus camera component is null.");
			return;
		}

		_sceneConstants._viewMatrix = _focusCameraComponent->getViewMatrix();
		_sceneConstants._projectionMatrix = _focusCameraComponent->getProjectionMatrix(16.0f / 9.0f);
		_sceneConstants._viewProjectionMatrix = _sceneConstants._projectionMatrix * _sceneConstants._viewMatrix;
		_sceneConstants._viewProjectionInverseMatrix = _sceneConstants._viewProjectionMatrix.inverse();

		if (_sceneConstantBuffer.getResource() == nullptr || _sceneConstantBuffer.getResourceView() == nullptr)
		{
			KEYH_ASSERT(false, "Initialize the scene constant buffer before updating scene constants.");
			return;
		}

		_sceneConstantBuffer.update(&_sceneConstants, sizeof(SceneConstants));
	}
}
