#pragma once
#include "UIMsdfData.h"

namespace keyh
{
	class UIMsdfEdgeColoring
	{
	public:
		// A turn of at least acos(cornerCosine) is treated as a corner.
		static bool colorEdges(UIMsdfOutline& outline, float cornerCosine = 0.5f);
	};
}
