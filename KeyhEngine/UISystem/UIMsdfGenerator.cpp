#include "UISystemPch.h"
#include "UIMsdfGenerator.h"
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

	bool UIMsdfGenerator::colorEdges(float cornerCosine, UIMsdfOutline& outline)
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

	struct MsdfEdgeDistance
	{
		double 	_squaredDistance = 0.0;
		double 	_alignment = 0.0;
		float 	_distance = 0.0f;
		bool 	_valid = false;
	};

	static double dotDistance(const float2& first, const float2& second)
	{
		return static_cast<double>(first._x) * second._x + static_cast<double>(first._y) * second._y;
	}

	static double evaluatePolynomial(double a, double b, double c, double d, double t)
	{
		return ((a * t + b) * t + c) * t + d;
	}

	static void addDistanceCandidate(
		const UIMsdfEdge& edge
		, const float2& point
		, double t
		, double& bestSquared
		, double& bestT
	)
	{
		if (t < 0.0 || t > 1.0)
			return;
		const float2 position = edge._type == EUIMsdfEdgeType::Line
			? edge._start + (edge._end - edge._start) * static_cast<float>(t)
			: SplineUtil::bezierEvaluateQuadratic(edge._start, edge._control, edge._end, static_cast<float>(t));
		const float2 delta = point - position;
		const double squared = dotDistance(delta, delta);
		if (squared < bestSquared)
		{
			bestSquared = squared;
			bestT = t;
		}
	}

	static void addIntervalRoots(
		const UIMsdfEdge& edge
		, const float2& point
		, double a
		, double b
		, double c
		, double d
		, double& bestSquared
		, double& bestT
	)
	{
		// Split the cubic at its stationary points. Each interval is monotone.
		double bounds[4] = { 0.0, 1.0, 1.0, 1.0 };
		uint32 count = 1;
		const double qa = 3.0 * a;
		const double qb = 2.0 * b;
		if (qa == 0.0)
		{
			if (qb != 0.0)
			{
				const double root = -c / qb;
				if (root > 0.0 && root < 1.0)
					bounds[count++] = root;
			}
		}
		else
		{
			const double discriminant = qb * qb - 4.0 * qa * c;
			if (discriminant >= 0.0)
			{
				const double root = sqrt(discriminant);
				const double first = (-qb - root) / (2.0 * qa);
				const double second = (-qb + root) / (2.0 * qa);
				if (first > 0.0 && first < 1.0)
					bounds[count++] = first;
				if (second > 0.0 && second < 1.0 && second != first)
					bounds[count++] = second;
			}
		}
		if (count == 3 && bounds[1] > bounds[2])
		{
			const double temp = bounds[1];
			bounds[1] = bounds[2];
			bounds[2] = temp;
		}
		bounds[count] = 1.0;
		for (uint32 index = 0; index < count; ++index)
		{
			double low = bounds[index];
			double high = bounds[index + 1];
			// Include stationary points to handle repeated roots.
			addDistanceCandidate(edge, point, low, bestSquared, bestT);
			double lowValue = evaluatePolynomial(a, b, c, d, low);
			const double highValue = evaluatePolynomial(a, b, c, d, high);
			if ((lowValue < 0.0 && highValue > 0.0) || (lowValue > 0.0 && highValue < 0.0))
			{
				for (uint32 iteration = 0; iteration < 40; ++iteration)
				{
					const double middle = (low + high) * 0.5;
					const double value = evaluatePolynomial(a, b, c, d, middle);
					if (value == 0.0)
					{
						low = high = middle;
						break;
					}
					if ((value < 0.0) == (lowValue < 0.0))
					{
						low = middle;
						lowValue = value;
					}
					else
						high = middle;
				}
				addDistanceCandidate(edge, point, (low + high) * 0.5, bestSquared, bestT);
			}
		}
	}

	static bool getEdgeDistance(const UIMsdfEdge& edge, const float2& point, MsdfEdgeDistance& result)
	{
		double bestSquared = -1.0;
		double bestT = 0.0;
		const float2 startDelta = edge._start - point;
		const float2 chord = edge._end - edge._start;
		if (edge._type == EUIMsdfEdgeType::Line)
		{
			const double length = dotDistance(chord, chord);
			if (length == 0.0)
				return false;
			double t = -dotDistance(startDelta, chord) / length;
			t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
			bestSquared = dotDistance(startDelta + chord * static_cast<float>(t), startDelta + chord * static_cast<float>(t));
			bestT = t;
		}
		else if (edge._type == EUIMsdfEdgeType::Quadratic)
		{
			const float2 quadratic = edge._start - edge._control * 2.0f + edge._end;
			const float2 linear = (edge._control - edge._start) * 2.0f;
			bestSquared = dotDistance(startDelta, startDelta);
			addDistanceCandidate(edge, point, 1.0, bestSquared, bestT);
			addIntervalRoots(edge, point,
				2.0 * dotDistance(quadratic, quadratic),
				3.0 * dotDistance(quadratic, linear),
				dotDistance(linear, linear) + 2.0 * dotDistance(quadratic, startDelta),
				dotDistance(linear, startDelta), bestSquared, bestT);
		}
		else
			return false;

		const float t = static_cast<float>(bestT);
		const float2 position = edge._type == EUIMsdfEdgeType::Line
			? edge._start + chord * t
			: SplineUtil::bezierEvaluateQuadratic(edge._start, edge._control, edge._end, t);
		float2 tangent = edge._type == EUIMsdfEdgeType::Line
			? chord : SplineUtil::bezierDerivativeQuadratic(edge._start, edge._control, edge._end, t);
		double tangentLength = dotDistance(tangent, tangent);
		if (tangentLength == 0.0)
		{
			tangent = chord;
			tangentLength = dotDistance(tangent, tangent);
			if (tangentLength == 0.0)
				return false;
		}
		const float2 delta = point - position;
		const double cross = static_cast<double>(tangent._x) * delta._y - static_cast<double>(tangent._y) * delta._x;
		const double projection = dotDistance(tangent, delta);
		const double magnitude = sqrt(bestSquared);
		double signedDistance = cross > 0.0 ? -magnitude : magnitude;
		// Extend endpoint tangents for the perpendicular distance used by MSDF.
		if ((bestT == 0.0 && projection < 0.0) || (bestT == 1.0 && projection > 0.0))
		{
			const double perpendicular = -cross / sqrt(tangentLength);
			if (perpendicular * perpendicular < bestSquared)
				signedDistance = perpendicular;
		}
		result._squaredDistance = bestSquared;
		result._alignment = magnitude > 0.0 ? projection * projection / (tangentLength * bestSquared) : 0.0;
		result._distance = static_cast<float>(signedDistance);
		result._valid = true;
		return true;
	}

	static void selectDistance(MsdfEdgeDistance& selected, const MsdfEdgeDistance& candidate)
	{
		if (selected._valid == false || candidate._squaredDistance < selected._squaredDistance
			|| (candidate._squaredDistance == selected._squaredDistance && candidate._alignment < selected._alignment))
			selected = candidate;
	}

	bool UIMsdfGenerator::evaluateDistance(
		const UIMsdfOutline& outline
		, const float2& point
		, float3& distance
	)
	{
		MsdfEdgeDistance channels[3];
		MsdfEdgeDistance nearest;

		for (size_t index = 0; index < outline._edges.size(); ++index)
		{
			const UIMsdfEdge& edge = outline._edges[index];
			MsdfEdgeDistance candidate;
			if (getEdgeDistance(edge, point, candidate) == false)
				return false;

			selectDistance(nearest, candidate);
			const uint8 color = static_cast<uint8>(edge._color);
			for (uint32 channel = 0; channel < 3; ++channel)
			{
				if ((color & (1 << channel)) != 0)
					selectDistance(channels[channel], candidate);
			}
		}

		if (nearest._valid == false)
			return false;

		distance._x = channels[0]._valid ? channels[0]._distance : nearest._distance;
		distance._y = channels[1]._valid ? channels[1]._distance : nearest._distance;
		distance._z = channels[2]._valid ? channels[2]._distance : nearest._distance;
		return true;
	}

	static void includeMsdfPoint(const float2& point, float2& minimum, float2& maximum)
	{
		if (point._x < minimum._x) minimum._x = point._x;
		if (point._y < minimum._y) minimum._y = point._y;
		if (point._x > maximum._x) maximum._x = point._x;
		if (point._y > maximum._y) maximum._y = point._y;
	}

	static void includeQuadraticExtremum(const UIMsdfEdge& edge, float start, float control, float end, float2& minimum, float2& maximum)
	{
		const float denominator = start - 2.0f * control + end;
		if (denominator == 0.0f)
			return;
		const float t = (start - control) / denominator;
		if (t > 0.0f && t < 1.0f)
			includeMsdfPoint(SplineUtil::bezierEvaluateQuadratic(edge._start, edge._control, edge._end, t), minimum, maximum);
	}

	static byte encodeMsdfDistance(float distance, float scale, float distanceRange)
	{
		const float value = 0.5f + distance * scale / distanceRange;
		if (value <= 0.0f) return 0;
		if (value >= 1.0f) return 255;
		return static_cast<byte>(value * 255.0f + 0.5f);
	}

	bool UIMsdfGenerator::generateGlyph(
		const UIMsdfOutline& outline
		, uint32 unitsPerEm
		, float pixelsPerEm
		, float distanceRange
		, UIMsdfGlyphBitmap& bitmap
		, float cornerCosine
	)
	{
		if (unitsPerEm == 0 || !(pixelsPerEm > 0.0f) || !(distanceRange > 0.0f)
			|| !_finite(pixelsPerEm) || !_finite(distanceRange))
			return false;

		UIMsdfOutline colored = outline;
		if (colorEdges(cornerCosine, colored) == false)
			return false;

		UIMsdfGlyphBitmap result;
		result._pixelsPerEm = pixelsPerEm;
		result._distanceRange = distanceRange;
		if (colored._edges.empty())
		{
			bitmap = keyh::move(result);
			return true;
		}

		float2 minimum = colored._edges[0]._start;
		float2 maximum = minimum;
		for (size_t index = 0; index < colored._edges.size(); ++index)
		{
			const UIMsdfEdge& edge = colored._edges[index];
			includeMsdfPoint(edge._start, minimum, maximum);
			includeMsdfPoint(edge._end, minimum, maximum);
			if (edge._type == EUIMsdfEdgeType::Quadratic)
			{
				includeQuadraticExtremum(edge, edge._start._x, edge._control._x, edge._end._x, minimum, maximum);
				includeQuadraticExtremum(edge, edge._start._y, edge._control._y, edge._end._y, minimum, maximum);
			}
		}

		const double scale = static_cast<double>(pixelsPerEm) / unitsPerEm;
		// Include the encoded distance range and one pixel of filtering padding.
		const double padding = ceil(static_cast<double>(distanceRange) * 0.5) + 1.0;
		const double left = floor(minimum._x * scale - padding);
		const double bottom = floor(minimum._y * scale - padding);
		const double right = ceil(maximum._x * scale + padding);
		const double top = ceil(maximum._y * scale + padding);
		const double width = right - left;
		const double height = top - bottom;
		if (!(width > 0.0 && width <= 65535.0 && height > 0.0 && height <= 65535.0)
			|| width * height > static_cast<double>(kInvalidUint32 / 3))
			return false;

		result._width = static_cast<uint32>(width);
		result._height = static_cast<uint32>(height);
		result._left = static_cast<float>(left / pixelsPerEm);
		result._bottom = static_cast<float>(bottom / pixelsPerEm);
		result._right = static_cast<float>(right / pixelsPerEm);
		result._top = static_cast<float>(top / pixelsPerEm);
		result._pixels.resize(static_cast<size_t>(result._width) * result._height * 3);
		for (uint32 y = 0; y < result._height; ++y)
		{
			for (uint32 x = 0; x < result._width; ++x)
			{
				const float2 point(
					static_cast<float>((left + x + 0.5) / scale),
					static_cast<float>((top - y - 0.5) / scale));
				float3 distance;
				if (evaluateDistance(colored, point, distance) == false)
					return false;
				const size_t offset = (static_cast<size_t>(y) * result._width + x) * 3;
				result._pixels[offset] = encodeMsdfDistance(distance._x, static_cast<float>(scale), distanceRange);
				result._pixels[offset + 1] = encodeMsdfDistance(distance._y, static_cast<float>(scale), distanceRange);
				result._pixels[offset + 2] = encodeMsdfDistance(distance._z, static_cast<float>(scale), distanceRange);
			}
		}
		bitmap = keyh::move(result);
		return true;
	}

	bool UIMsdfGenerator::buildAtlas(
		const Vector<UIMsdfAtlasSource>& sources
		, uint32 atlasWidth
		, UIMsdfAtlas& atlas
	)
	{
		if (sources.empty() || atlasWidth < 3 || atlasWidth > 65535)
			return false;

		UIMsdfAtlas result;
		result._width = atlasWidth;
		result._pixelsPerEm = sources[0]._bitmap._pixelsPerEm;
		result._distanceRange = sources[0]._bitmap._distanceRange;
		if (!(result._pixelsPerEm > 0.0f && result._pixelsPerEm <= FLT_MAX)
			|| !(result._distanceRange > 0.0f && result._distanceRange <= FLT_MAX))
			return false;

		HashSet<uint16> glyphIndices;
		uint32 x = 1;
		uint32 y = 1;
		uint32 rowHeight = 0;
		for (const UIMsdfAtlasSource& source : sources)
		{
			if (glyphIndices.find(source._glyphIndex).isFound())
				return false;

			glyphIndices.insert(source._glyphIndex);

			const UIMsdfGlyphBitmap& bitmap = source._bitmap;
			if (bitmap._pixelsPerEm != result._pixelsPerEm || bitmap._distanceRange != result._distanceRange)
				return false;

			if (bitmap._width > 65535 || bitmap._height > 65535
				|| (bitmap._width == 0) != (bitmap._height == 0))
				return false;

			const uint64 pixelBytes = static_cast<uint64>(bitmap._width) * bitmap._height * 3;
			if (pixelBytes != bitmap._pixels.size())
				return false;

			UIMsdfGlyph glyph;
			glyph._glyphIndex = source._glyphIndex;
			glyph._left = bitmap._left;
			glyph._bottom = bitmap._bottom;
			glyph._right = bitmap._right;
			glyph._top = bitmap._top;
			if (bitmap._width > 0)
			{
				// Leave a one-pixel border and gap for texture filtering.
				if (bitmap._width > atlasWidth - 2)
					return false;

				if (x + bitmap._width + 1 > atlasWidth)
				{
					x = 1;
					y += rowHeight + 1;
					rowHeight = 0;
				}

				if (y + bitmap._height + 1 > 65535)
					return false;

				glyph._atlasRect._x = x;
				glyph._atlasRect._y = y;
				glyph._atlasRect._width = bitmap._width;
				glyph._atlasRect._height = bitmap._height;
				x += bitmap._width + 1;
				if (bitmap._height > rowHeight)
					rowHeight = bitmap._height;
			}
			result._glyphs.push_back(glyph);
		}

		result._height = rowHeight > 0 ? y + rowHeight + 1 : 0;
		const uint64 atlasBytes = static_cast<uint64>(result._width) * result._height * 3;
		if (atlasBytes > kInvalidUint32 || atlasBytes > SIZE_MAX)
			return false;

		result._pixels.resize(static_cast<size_t>(atlasBytes));
		if (atlasBytes != 0)
			memset(result._pixels.data(), 0, static_cast<size_t>(atlasBytes));

		for (size_t index = 0; index < sources.size(); ++index)
		{
			const UIMsdfGlyphBitmap& bitmap = sources[index]._bitmap;
			const UIGlyphAtlasRect& rect = result._glyphs[index]._atlasRect;
			for (uint32 row = 0; row < bitmap._height; ++row)
			{
				const size_t destination = (static_cast<size_t>(rect._y + row) * result._width + rect._x) * 3;
				const size_t sourceOffset = static_cast<size_t>(row) * bitmap._width * 3;
				memcpy(result._pixels.data() + destination, bitmap._pixels.data() + sourceOffset,
					static_cast<size_t>(bitmap._width) * 3);
			}
		}
		atlas = keyh::move(result);
		return true;
	}
}
