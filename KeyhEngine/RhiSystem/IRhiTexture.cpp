#include "RhiSystemPch.h"
#include "IRhiTexture.h"

namespace keyh
{
	IRhiTexture::IRhiTexture(const RhiTextureDesc& desc)
		: _desc(desc)
	{}
}
