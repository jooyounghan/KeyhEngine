#include "RenderSystemPch.h"
#include "TextureData.h"
#include "ResourceLoader.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(TextureData);
	static constexpr uint32 kDdsMagic = 0x20534444;
	static constexpr uint32 kDdsDx10FourCC = 0x30315844;
	static constexpr uint32 kDdsDxt1FourCC = 0x31545844;
	static constexpr uint32 kDdsDxt3FourCC = 0x33545844;
	static constexpr uint32 kDdsDxt5FourCC = 0x35545844;
	static constexpr uint32 kDdsAti1FourCC = 0x31495441;
	static constexpr uint32 kDdsAti2FourCC = 0x32495441;
	static constexpr uint32 kDdsBc4UFourCC = 0x55344342;
	static constexpr uint32 kDdsBc4SFourCC = 0x53344342;
	static constexpr uint32 kDdsBc5UFourCC = 0x55354342;
	static constexpr uint32 kDdsBc5SFourCC = 0x53354342;
	static constexpr uint32 kDdsPixelFormatFourCCFlag = 0x4;
	static constexpr uint32 kDdsPixelFormatRgbFlag = 0x40;
	static constexpr uint32 kDdsHeaderDepthFlag = 0x800000;
	static constexpr uint32 kDdsHeaderPitchFlag = 0x8;
	static constexpr uint32 kDdsVolumeCaps = 0x200000;
	static constexpr uint32 kDdsCubeMapAndFacesCaps = 0xfe00;
	static constexpr uint32 kDdsTextureCubeFlag = 0x4;
	static constexpr uint32 kDdsTexture1D = 2;
	static constexpr uint32 kDdsTexture2D = 3;
	static constexpr uint32 kDdsTexture3D = 4;
	static constexpr uint32 kDdsCubeFaceCount = 6;

	static constexpr uint32 kDdsByte0Mask = 0x000000ff;
	static constexpr uint32 kDdsByte1Mask = 0x0000ff00;
	static constexpr uint32 kDdsByte2Mask = 0x00ff0000;
	static constexpr uint32 kDdsByte3Mask = 0xff000000;

	static constexpr uint32 kDdsDxgiFormat_R32G32B32A32_Float = 2;
	static constexpr uint32 kDdsDxgiFormat_R32G32B32_Float = 6;
	static constexpr uint32 kDdsDxgiFormat_R16G16B16A16_Float = 10;
	static constexpr uint32 kDdsDxgiFormat_R32G32_Float = 16;
	static constexpr uint32 kDdsDxgiFormat_R8G8B8A8_UNorm = 28;
	static constexpr uint32 kDdsDxgiFormat_R8G8B8A8_UNorm_SRGB = 29;
	static constexpr uint32 kDdsDxgiFormat_R16G16_Float = 34;
	static constexpr uint32 kDdsDxgiFormat_R32_Float = 41;
	static constexpr uint32 kDdsDxgiFormat_BC1_UNorm = 71;
	static constexpr uint32 kDdsDxgiFormat_BC1_UNorm_SRGB = 72;
	static constexpr uint32 kDdsDxgiFormat_BC2_UNorm = 74;
	static constexpr uint32 kDdsDxgiFormat_BC2_UNorm_SRGB = 75;
	static constexpr uint32 kDdsDxgiFormat_BC3_UNorm = 77;
	static constexpr uint32 kDdsDxgiFormat_BC3_UNorm_SRGB = 78;
	static constexpr uint32 kDdsDxgiFormat_BC4_UNorm = 80;
	static constexpr uint32 kDdsDxgiFormat_BC4_SNorm = 81;
	static constexpr uint32 kDdsDxgiFormat_BC5_UNorm = 83;
	static constexpr uint32 kDdsDxgiFormat_BC5_SNorm = 84;
	static constexpr uint32 kDdsDxgiFormat_B8G8R8A8_UNorm = 87;
	static constexpr uint32 kDdsDxgiFormat_B8G8R8A8_UNorm_SRGB = 91;
	static constexpr uint32 kDdsDxgiFormat_BC7_UNorm = 98;
	static constexpr uint32 kDdsDxgiFormat_BC7_UNorm_SRGB = 99;

	static constexpr uint32 kDdsLegacyFormat_R16G16_Float = 112;
	static constexpr uint32 kDdsLegacyFormat_R16G16B16A16_Float = 113;
	static constexpr uint32 kDdsLegacyFormat_R32_Float = 114;
	static constexpr uint32 kDdsLegacyFormat_R32G32_Float = 115;
	static constexpr uint32 kDdsLegacyFormat_R32G32B32A32_Float = 116;

	struct DdsPixelFormat
	{
		uint32 _size;
		uint32 _flags;
		uint32 _fourCC;
		uint32 _bits;
		uint32 _red;
		uint32 _green;
		uint32 _blue;
		uint32 _alpha;
	};

	struct DdsHeader
	{
		uint32			_size;
		uint32			_flags;
		uint32			_height;
		uint32			_width;
		uint32			_pitch;
		uint32			_depth;
		uint32			_mipLevels;
		uint32			_reserved[11];
		DdsPixelFormat	_pixelFormat;
		uint32			_caps;
		uint32			_caps2;
		uint32			_caps3;
		uint32			_caps4;
		uint32			_reserved2;
	};
	KEYH_STATIC_ASSERT(sizeof(DdsHeader) == 124, "DDS header must match the file layout.");

	struct DdsHeader10
	{
		uint32 _format;
		uint32 _dimension;
		uint32 _miscFlag;
		uint32 _arraySize;
		uint32 _miscFlags2;
	};
	KEYH_STATIC_ASSERT(sizeof(DdsHeader10) == 20, "DDS DX10 header must match the file layout.");

	static EResourceFormat getDdsFormat(
		const DdsPixelFormat& pixelFormat
		, const DdsHeader10* header10 = nullptr
	)
	{
		if (header10 != nullptr)
		{
			switch (header10->_format)
			{
			case kDdsDxgiFormat_R32G32B32A32_Float: return EResourceFormat::R32G32B32A32_Float;
			case kDdsDxgiFormat_R32G32B32_Float: return EResourceFormat::R32G32B32_Float;
			case kDdsDxgiFormat_R16G16B16A16_Float: return EResourceFormat::R16G16B16A16_Float;
			case kDdsDxgiFormat_R32G32_Float: return EResourceFormat::R32G32_Float;
			case kDdsDxgiFormat_R8G8B8A8_UNorm: return EResourceFormat::R8G8B8A8_UNorm;
			case kDdsDxgiFormat_R8G8B8A8_UNorm_SRGB: return EResourceFormat::R8G8B8A8_UNorm_SRGB;
			case kDdsDxgiFormat_R16G16_Float: return EResourceFormat::R16G16_Float;
			case kDdsDxgiFormat_R32_Float: return EResourceFormat::R32_Float;
			case kDdsDxgiFormat_BC1_UNorm: return EResourceFormat::BC1_UNorm;
			case kDdsDxgiFormat_BC1_UNorm_SRGB: return EResourceFormat::BC1_UNorm_SRGB;
			case kDdsDxgiFormat_BC2_UNorm: return EResourceFormat::BC2_UNorm;
			case kDdsDxgiFormat_BC2_UNorm_SRGB: return EResourceFormat::BC2_UNorm_SRGB;
			case kDdsDxgiFormat_BC3_UNorm: return EResourceFormat::BC3_UNorm;
			case kDdsDxgiFormat_BC3_UNorm_SRGB: return EResourceFormat::BC3_UNorm_SRGB;
			case kDdsDxgiFormat_BC4_UNorm: return EResourceFormat::BC4_UNorm;
			case kDdsDxgiFormat_BC4_SNorm: return EResourceFormat::BC4_SNorm;
			case kDdsDxgiFormat_BC5_UNorm: return EResourceFormat::BC5_UNorm;
			case kDdsDxgiFormat_BC5_SNorm: return EResourceFormat::BC5_SNorm;
			case kDdsDxgiFormat_B8G8R8A8_UNorm: return EResourceFormat::B8G8R8A8_UNorm;
			case kDdsDxgiFormat_B8G8R8A8_UNorm_SRGB: return EResourceFormat::B8G8R8A8_UNorm_SRGB;
			case kDdsDxgiFormat_BC7_UNorm: return EResourceFormat::BC7_UNorm;
			case kDdsDxgiFormat_BC7_UNorm_SRGB: return EResourceFormat::BC7_UNorm_SRGB;
			default: return EResourceFormat::Unknown;
			}
		}

		if ((pixelFormat._flags & kDdsPixelFormatFourCCFlag) != 0)
		{
			switch (pixelFormat._fourCC)
			{
			case kDdsDxt1FourCC: return EResourceFormat::BC1_UNorm;
			case kDdsDxt3FourCC: return EResourceFormat::BC2_UNorm;
			case kDdsDxt5FourCC: return EResourceFormat::BC3_UNorm;
			case kDdsAti1FourCC:
			case kDdsBc4UFourCC: return EResourceFormat::BC4_UNorm;
			case kDdsBc4SFourCC: return EResourceFormat::BC4_SNorm;
			case kDdsAti2FourCC:
			case kDdsBc5UFourCC: return EResourceFormat::BC5_UNorm;
			case kDdsBc5SFourCC: return EResourceFormat::BC5_SNorm;
			case kDdsLegacyFormat_R16G16_Float: return EResourceFormat::R16G16_Float;
			case kDdsLegacyFormat_R16G16B16A16_Float: return EResourceFormat::R16G16B16A16_Float;
			case kDdsLegacyFormat_R32_Float: return EResourceFormat::R32_Float;
			case kDdsLegacyFormat_R32G32_Float: return EResourceFormat::R32G32_Float;
			case kDdsLegacyFormat_R32G32B32A32_Float: return EResourceFormat::R32G32B32A32_Float;
			default: return EResourceFormat::Unknown;
			}
		}

		if ((pixelFormat._flags & kDdsPixelFormatRgbFlag) != 0
			&& pixelFormat._bits == 32
			&& pixelFormat._green == kDdsByte1Mask
			&& pixelFormat._alpha == kDdsByte3Mask
		)
		{
			if (pixelFormat._red == kDdsByte0Mask && pixelFormat._blue == kDdsByte2Mask)
				return EResourceFormat::R8G8B8A8_UNorm;

			if (pixelFormat._red == kDdsByte2Mask && pixelFormat._blue == kDdsByte0Mask)
				return EResourceFormat::B8G8R8A8_UNorm;
		}
		return EResourceFormat::Unknown;
	}

	TextureData::~TextureData()
	{}

	Ptr<TextureData> TextureData::loadFromFile(
		const StaticStringA& directory
		, const utf8* fileName
		, const utf8* fileExtension
	)
	{
		if (fileName == nullptr || fileExtension == nullptr)
			return nullptr;

		StaticBufferA<kMaxPathLength> path;
		path.format("%s\\%s%s", directory.c_str(), fileName, fileExtension);

		File file;
		if (file.load(path.getBuffer()) == false || file.getFileSize() < sizeof(uint32) + sizeof(DdsHeader))
			return nullptr;

		uint32 magic = 0;
		DdsHeader header = {};
		memcpy(&magic, file.getStringBuffer(), sizeof(magic));
		memcpy(&header, file.getStringBuffer() + sizeof(uint32), sizeof(header));
		if (magic != kDdsMagic || header._size != sizeof(DdsHeader) || header._pixelFormat._size != sizeof(DdsPixelFormat))
			return nullptr;

		size_t dataOffset = sizeof(uint32) + sizeof(DdsHeader);
		Ptr<TextureData> result = makePtr<TextureData>();
		result->_textureName = FlyweightStringA(fileName);
		RhiTextureDesc& desc = result->_textureDesc;
		desc._width = header._width;
		desc._height = header._height;
		desc._mipLevels = header._mipLevels == 0 ? 1 : header._mipLevels;

		const bool hasHeader10 = (header._pixelFormat._flags & kDdsPixelFormatFourCCFlag) != 0
			&& header._pixelFormat._fourCC == kDdsDx10FourCC;

		if (hasHeader10)
		{
			if (file.getFileSize() < dataOffset + sizeof(DdsHeader10))
				return nullptr;

			DdsHeader10 header10;
			memcpy(&header10, file.getStringBuffer() + dataOffset, sizeof(header10));
			dataOffset += sizeof(DdsHeader10);
			if (header10._arraySize == 0 || header10._arraySize > 2048)
				return nullptr;

			desc._format = getDdsFormat(header._pixelFormat, &header10);
			desc._depthOrArraySize = header10._arraySize;
			result->_isCubeMap = (header10._miscFlag & kDdsTextureCubeFlag) != 0;

			switch (header10._dimension)
			{
			case kDdsTexture1D:
				if (header._height != 1 || result->_isCubeMap)
					return nullptr;
				desc._dimension = EResourceDimension::Texture1D;
				break;
			case kDdsTexture2D:
				if (result->_isCubeMap)
					desc._depthOrArraySize *= kDdsCubeFaceCount;
				break;
			case kDdsTexture3D:
				if (header10._arraySize != 1 || result->_isCubeMap || (header._flags & kDdsHeaderDepthFlag) == 0)
					return nullptr;
				desc._dimension = EResourceDimension::Texture3D;
				desc._depthOrArraySize = header._depth;
				break;
			default: return nullptr;
			}
		}
		else
		{
			desc._format = getDdsFormat(header._pixelFormat);
			if ((header._caps2 & kDdsVolumeCaps) != 0)
			{
				desc._dimension = EResourceDimension::Texture3D;
				desc._depthOrArraySize = header._depth;
			}
			if ((header._caps2 & kDdsCubeMapAndFacesCaps) != 0)
			{
				if ((header._caps2 & kDdsCubeMapAndFacesCaps) != kDdsCubeMapAndFacesCaps || desc._dimension == EResourceDimension::Texture3D)
					return nullptr;
				result->_isCubeMap = true;
				desc._depthOrArraySize = kDdsCubeFaceCount;
			}
		}

		uint32 maxDimension = desc._width > desc._height ? desc._width : desc._height;
		if (desc._dimension == EResourceDimension::Texture3D && desc._depthOrArraySize > maxDimension)
			maxDimension = desc._depthOrArraySize;

		uint32 maxMipLevels = 1;
		while ((maxDimension >>= 1) != 0)
			++maxMipLevels;

		if (desc._mipLevels > maxMipLevels)
			return nullptr;

		if (desc._depthOrArraySize == 0)
			return nullptr;

		const bool isVolume = desc._dimension == EResourceDimension::Texture3D;
		const uint32 arraySize = isVolume ? 1 : desc._depthOrArraySize;
		const size_t payloadSize = file.getFileSize() - dataOffset;
		uint64 dataSize = 0;
		// DDS stores each array slice or cube face with its complete mip chain.
		for (uint32 arrayIndex = 0; arrayIndex < arraySize; ++arrayIndex)
		{
			uint32 depth = isVolume ? desc._depthOrArraySize : 1;
			for (uint32 mipLevel = 0; mipLevel < desc._mipLevels; ++mipLevel)
			{
				uint64 rowPitch = 0;
				uint64 slicePitch = 0;
				if (desc.getLayout(mipLevel, rowPitch, slicePitch) == false)
					return nullptr;

				if (mipLevel == 0 && (header._flags & kDdsHeaderPitchFlag) != 0)
				{
					if (header._pitch < rowPitch)
						return nullptr;
					slicePitch = (slicePitch / rowPitch) * header._pitch;
					rowPitch = header._pitch;
				}

				if (dataSize > payloadSize || slicePitch > (payloadSize - dataSize) / depth)
					return nullptr;

				RhiTextureSubresourceData& subresource = result->_subresources.emplace_back();
				subresource._offset = dataSize;
				subresource._rowPitch = rowPitch;
				subresource._slicePitch = slicePitch;
				subresource._sizeInBytes = slicePitch * depth;

				dataSize += subresource._sizeInBytes;
				depth = depth > 1 ? depth / 2 : 1;
			}
		}

		result->_data.resize(static_cast<size_t>(dataSize));
		memcpy(result->_data.data(), file.getStringBuffer() + dataOffset, static_cast<size_t>(dataSize));

		return result;
	}

	bool TextureData::isReady() const
	{
		return _textureResource != nullptr
			? _textureResource->get()->isReady()
			: _texture.isValid();
	}

	uint32 TextureData::getTextureIndex() const
	{
		if (_textureResource != nullptr)
			return _textureResource->get()->getTextureIndex();

		return _texture.getResourceView() != nullptr ?
			_texture.getResourceView()->getBindlessDescriptorIndex()
			: kInvalidUint32;
	}
}

#include "generated/TextureData.reflect_generated.cpp.inl"
