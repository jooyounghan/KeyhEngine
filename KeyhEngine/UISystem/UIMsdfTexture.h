#pragma once
#include "RhiAsyncUploadResource.h"

namespace keyh
{
	struct UIMsdfAtlas;

	class UIMsdfTexture
	{
	public:
		UIMsdfTexture() = default;
		~UIMsdfTexture() = default;
		REMOVE_COPY(UIMsdfTexture);
		REMOVE_MOVE(UIMsdfTexture);

	public:
		bool initialize(
			IRhiDevice* device
			, RhiUploadManager* uploadManager
			, const UIMsdfAtlas& atlas
		);
		bool isReady() const;
		uint32 getTextureIndex() const;

	public:
		inline float getDistanceRange() const { return _distanceRange; }

	private:
		RhiAsyncBindlessTexture _texture;
		float _distanceRange = 0.0f;
	};
}
