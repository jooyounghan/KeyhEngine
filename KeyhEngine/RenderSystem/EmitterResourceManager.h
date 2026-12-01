#pragma once
#include "EmitterData.h"
#include "EffectConstants.h"
#include "ReflectiveResourceLoader.h"

namespace keyh
{
	class IRhiDevice;

	class EmitterResourceManager : public ReflectiveResourceLoader<EmitterData>
	{
	public:
		EmitterResourceManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
			, const utf8* relativePath
			, const utf8* fileExtension
		);
		~EmitterResourceManager() override = default;

	private:
		virtual void onResourceLoad(
			const FlyweightStringA& resourceName
			, EmitterData* resource
		) override;
		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, EmitterData* resource
		) override;

	private:
		Mutex _mutex;

	private:
		Queue<uint32>	_emitterDataIndexQueue;
		EmitterDataList _emitterDataList;

	private:
		RhiAsyncBindlessBuffer	_emitterVariableDataBuffer;
		EmitterVariableData		_emitterVariableDataList[kMaxEmitterDataCount];

	private:
		IRhiDevice* _rhiDevice = nullptr;

	public:
		void updateEmitterDataBuffer();
	};
}
