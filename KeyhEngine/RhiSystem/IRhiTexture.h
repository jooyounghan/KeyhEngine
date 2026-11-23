#pragma once
#include "RhiEnum.h"

namespace keyh
{
	struct RhiTextureDesc
	{
		uint32				_width = 1;
		uint32				_height = 1;
		uint32				_depthOrArraySize = 1;
		uint32				_mipLevels = 1;
		uint32				_sampleCount = 1;
		EResourceFormat		_format = EResourceFormat::Unknown;
		EResourceDimension	_dimension = EResourceDimension::Texture2D;
		EResourceFlag		_resourceFlags = EResourceFlag::None;
		EResourceStateFlag		_resourceStateFlags = EResourceStateFlag::Common;

		bool getLayout(uint32 mipLevel, uint64& rowPitch, uint64& slicePitch) const;
	};

	struct RhiTextureSubresourceData
	{
		uint64 _offset = 0;
		uint64 _rowPitch = 0;
		uint64 _slicePitch = 0;
		uint64 _sizeInBytes = 0;
	};

	struct RhiTextureFootprint
	{
		uint64 _offset = 0;
		uint64 _rowSize = 0;
		uint32 _rowPitch = 0;
		uint32 _rowCount = 0;
		uint32 _width = 0;
		uint32 _height = 0;
		uint32 _depth = 0;
	};

	class IRhiTexture
	{
	public:
		IRhiTexture(const RhiTextureDesc& desc);
		virtual ~IRhiTexture() = default;

	protected:
		virtual void initializeUploadFootprints() = 0;

	public:
		inline const RhiTextureDesc& getDesc() const { return _desc; }

	public:
		inline uint64 getUploadSizeInBytes() const { return _uploadSizeInBytes; }
		inline const Vector<RhiTextureFootprint>& getUploadFootprints() const { return _uploadFootprints; }

	protected:
		RhiTextureDesc _desc;

	protected:
		Vector<RhiTextureFootprint>	_uploadFootprints;
		uint64						_uploadSizeInBytes = 0;
	};
}
