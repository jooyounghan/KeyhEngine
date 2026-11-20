#include "RhiSystemPch.h"
#include "IRhiTexture.h"

namespace keyh
{
	bool RhiTextureDesc::getLayout(uint32 mipLevel, uint64& rowPitch, uint64& slicePitch) const
	{
		rowPitch = 0;
		slicePitch = 0;
		if (_width == 0 || _height == 0 || mipLevel >= _mipLevels || mipLevel >= 32)
			return false;

		uint32 bytesPerBlock = 0;
		uint32 blockSize = 1;
		switch (_format)
		{
		case EResourceFormat::BC1_UNorm:
		case EResourceFormat::BC1_UNorm_SRGB:
		case EResourceFormat::BC4_UNorm:
		case EResourceFormat::BC4_SNorm:
			bytesPerBlock = 8;
			blockSize = 4;
			break;
		case EResourceFormat::BC2_UNorm:
		case EResourceFormat::BC2_UNorm_SRGB:
		case EResourceFormat::BC3_UNorm:
		case EResourceFormat::BC3_UNorm_SRGB:
		case EResourceFormat::BC5_UNorm:
		case EResourceFormat::BC5_SNorm:
		case EResourceFormat::BC7_UNorm:
		case EResourceFormat::BC7_UNorm_SRGB:
			bytesPerBlock = 16;
			blockSize = 4;
			break;
		case EResourceFormat::R16G16_Float:
		case EResourceFormat::R8G8B8A8_UNorm:
		case EResourceFormat::R8G8B8A8_UNorm_SRGB:
		case EResourceFormat::B8G8R8A8_UNorm:
		case EResourceFormat::B8G8R8A8_UNorm_SRGB:
		case EResourceFormat::R32_Float:
		case EResourceFormat::D32_Float:
			bytesPerBlock = 4;
			break;
		case EResourceFormat::R16G16B16A16_Float:
		case EResourceFormat::R32G32_Float:
			bytesPerBlock = 8;
			break;
		case EResourceFormat::R32G32B32_Float:
			bytesPerBlock = 12;
			break;
		case EResourceFormat::R32G32B32A32_Float:
			bytesPerBlock = 16;
			break;
		default: return false;
		}

		const uint32 mipWidth = _width >> mipLevel;
		const uint32 mipHeight = _height >> mipLevel;
		const uint64 width = mipWidth == 0 ? 1 : mipWidth;
		const uint64 height = mipHeight == 0 ? 1 : mipHeight;
		const uint64 blockColumns = (width + blockSize - 1) / blockSize;
		const uint64 blockRows = (height + blockSize - 1) / blockSize;
		const uint64 calculatedRowPitch = blockColumns * bytesPerBlock;

		if (calculatedRowPitch > UINT64_MAX / blockRows)
			return false;

		rowPitch = calculatedRowPitch;
		slicePitch = rowPitch * blockRows;
		return true;
	}

	IRhiTexture::IRhiTexture(const RhiTextureDesc& desc)
		: _desc(desc)
	{
	}
}
