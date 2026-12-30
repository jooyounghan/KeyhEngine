#include "UISystemPch.h"
#include "SplineUtil.h"

namespace keyh
{
	float2 SplineUtil::bezierEvaluateQuadratic(
		const float2& start
		, const float2& control
		, const float2& end
		, float t
	)
	{
		const float2 first = start + (control - start) * t;
		const float2 second = control + (end - control) * t;
		return first + (second - first) * t;
	}

	float2 SplineUtil::bezierDerivativeQuadratic(
		const float2& start
		, const float2& control
		, const float2& end
		, float t
	)
	{
		return ((control - start) * (1.0f - t) + (end - control) * t) * 2.0f;
	}

	void SplineUtil::bezierSplitQuadratic(
		const float2& start
		, const float2& control
		, const float2& end
		, float t
		, float2& firstControl
		, float2& splitPoint
		, float2& secondControl
	)
	{
		const float2 first = start + (control - start) * t;
		const float2 second = control + (end - control) * t;
		const float2 point = first + (second - first) * t;
		firstControl = first;
		splitPoint = point;
		secondControl = second;
	}
}
