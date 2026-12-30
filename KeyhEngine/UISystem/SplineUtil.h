#pragma once

namespace keyh
{
	struct SplineUtil
	{
		static float2 bezierEvaluateQuadratic(
			const float2& start
			, const float2& control
			, const float2& end
			, float t
		);

		static float2 bezierDerivativeQuadratic(
			const float2& start
			, const float2& control
			, const float2& end
			, float t
		);

		static void bezierSplitQuadratic(
			const float2& start
			, const float2& control
			, const float2& end
			, float t
			, float2& firstControl
			, float2& splitPoint
			, float2& secondControl
		);
	};
}
