#include "UISystemPch.h"
#include "UIMsdfEdgeColoring.h"
#include "SplineUtil.h"

namespace keyh
{
	static void splitMsdfEdge(const UIMsdfEdge& edge, float t, UIMsdfEdge& first, UIMsdfEdge& second)
	{
		first = edge;
		second = edge;
		if (edge._type == EUIMsdfEdgeType::Line)
		{
			const float2 midpoint = edge._start + (edge._end - edge._start) * t;
			first._end = midpoint;
			second._start = midpoint;
			return;
		}
		float2 firstControl;
		float2 midpoint;
		float2 secondControl;
		SplineUtil::bezierSplitQuadratic(edge._start, edge._control, edge._end, t, firstControl, midpoint, secondControl);
		first._control = firstControl;
		first._end = midpoint;
		second._start = midpoint;
		second._control = secondControl;
	}

	static float2 getMsdfTangent(const UIMsdfEdge& edge, bool atEnd)
	{
		float2 tangent;
		if (edge._type == EUIMsdfEdgeType::Quadratic)
		{
			tangent = SplineUtil::bezierDerivativeQuadratic(edge._start, edge._control, edge._end, atEnd ? 1.0f : 0.0f);

			if (tangent._x != 0.0f || tangent._y != 0.0f)
				return tangent;
		}
		tangent._x = edge._end._x - edge._start._x;
		tangent._y = edge._end._y - edge._start._y;
		return tangent;
	}

	static bool isMsdfCorner(const UIMsdfEdge& previous, const UIMsdfEdge& next, float cornerCosine)
	{
		const float2 incoming = getMsdfTangent(previous, true);
		const float2 outgoing = getMsdfTangent(next, false);
		const float dot = incoming._x * outgoing._x + incoming._y * outgoing._y;
		const float incomingLength = incoming._x * incoming._x + incoming._y * incoming._y;
		const float outgoingLength = outgoing._x * outgoing._x + outgoing._y * outgoing._y;
		if (incomingLength == 0.0f || outgoingLength == 0.0f)
			return false;
		return dot <= 0.0f || dot * dot <= cornerCosine * cornerCosine * incomingLength * outgoingLength;
	}

	bool UIMsdfEdgeColoring::colorEdges(UIMsdfOutline& outline, float cornerCosine)
	{
		if (!(cornerCosine >= 0.0f && cornerCosine < 1.0f))
			return false;
		UIMsdfOutline colored;
		size_t first = 0;
		for (size_t contour = 0; contour < outline._contourEnds.size(); ++contour)
		{
			const size_t last = outline._contourEnds[contour];
			if (last < first || last >= outline._edges.size())
				return false;
			const size_t count = last - first + 1;
			Vector<byte> corners;
			corners.resize(count);
			size_t cornerCount = 0;
			size_t firstCorner = 0;
			for (size_t index = 0; index < count; ++index)
			{
				const size_t previous = index == 0 ? last : first + index - 1;
				const UIMsdfEdge& edge = outline._edges[first + index];
				const UIMsdfEdge& prev = outline._edges[previous];
				if (prev._end._x != edge._start._x || prev._end._y != edge._start._y)
					return false;
				if (isMsdfCorner(prev, edge, cornerCosine))
				{
					if (cornerCount == 0)
						firstCorner = index;
					++cornerCount;
					corners[index] = 1;
				}
				else
					corners[index] = 0;
			}

			size_t run = 0;
			for (size_t step = 0; step < count; ++step)
			{
				const size_t index = (firstCorner + step) % count;
				UIMsdfEdge edge = outline._edges[first + index];
				if (cornerCount == 0)
				{
					edge._color = EUIMsdfEdgeColor::White;
					colored._edges.push_back(edge);
				}
				else if (cornerCount == 1)
				{
					// Split each edge into thirds to give a single-corner contour two distinct colors.
					UIMsdfEdge a;
					UIMsdfEdge remainder;
					UIMsdfEdge b;
					UIMsdfEdge c;
					splitMsdfEdge(edge, 1.0f / 3.0f, a, remainder);
					splitMsdfEdge(remainder, 0.5f, b, c);
					const size_t piece = step * 3;
					a._color = piece < count ? EUIMsdfEdgeColor::Cyan
						: (piece < count * 2 ? EUIMsdfEdgeColor::White : EUIMsdfEdgeColor::Magenta);
					b._color = piece + 1 < count ? EUIMsdfEdgeColor::Cyan
						: (piece + 1 < count * 2 ? EUIMsdfEdgeColor::White : EUIMsdfEdgeColor::Magenta);
					c._color = piece + 2 < count ? EUIMsdfEdgeColor::Cyan
						: (piece + 2 < count * 2 ? EUIMsdfEdgeColor::White : EUIMsdfEdgeColor::Magenta);
					colored._edges.push_back(a);
					colored._edges.push_back(b);
					colored._edges.push_back(c);
				}
				else
				{
					if (step != 0 && corners[index] != 0)
						++run;
					edge._color = (cornerCount % 2 != 0 && run == cornerCount - 1)
						? EUIMsdfEdgeColor::Yellow
						: (run % 2 == 0 ? EUIMsdfEdgeColor::Cyan : EUIMsdfEdgeColor::Magenta);
					colored._edges.push_back(edge);
				}
			}
			if (colored._edges.size() > kInvalidUint32)
				return false;
			colored._contourEnds.push_back(static_cast<uint32>(colored._edges.size() - 1));
			first = last + 1;
		}
		if (first != outline._edges.size())
			return false;
		outline = keyh::move(colored);
		return true;
	}
}
