#include "RenderSystemPch.h"
#include "SceneRenderer.h"

#include "IRhiDevice.h"
#include "IRhiBuffer.h"
#include "IRhiBindlessHandle.h"

#include "CameraComponent.h"

namespace keyh
{
	SceneRenderer::~SceneRenderer()
	{}

	void SceneRenderer::initialize(IRhiDevice* rhiDevice)
	{
		if (rhiDevice == nullptr)
		{
			KEYH_ASSERT(false, "RHI device is null.");
			return;
		}

		RhiBufferDesc sceneConstantBufferDesc;
		sceneConstantBufferDesc._width = sizeof(SceneConstants);
		sceneConstantBufferDesc._dimension = EResourceDimension::Buffer;

		_sceneConstantBuffer = rhiDevice->createBuffer(sceneConstantBufferDesc, EHeapType::Upload);
		_mappedSceneConstantBufferData = _sceneConstantBuffer->map();
		updateSceneConstants();

		_sceneConstantBufferBindlessHandle = rhiDevice->createBufferBindlessHandle(
			_sceneConstantBuffer.get()
		);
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


		if (_mappedSceneConstantBufferData == nullptr)
		{
			KEYH_ASSERT(false, "Scene constant buffer is not mapped.");
			return;
		}
		memcpy(_mappedSceneConstantBufferData, &_sceneConstants, sizeof(SceneConstants));
	}
}
