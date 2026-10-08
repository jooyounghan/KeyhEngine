#include "RhiSystemPch.h"
#include "IRhiFence.h"

namespace keyh
{
	IRhiFence::IRhiFence(const RhiFenceDesc& desc)
		: _desc(desc)
	{}
}
