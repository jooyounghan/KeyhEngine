#include "UISystemPch.h"
#include "UIDrawCommand.h"

#include <Windows.h>

namespace keyh
{
	void UIDrawCommandBuffer::clear()
	{
		_count = 0;
		_overflow = false;
	}

	bool UIDrawCommandGenerator::append(const UIViewData& viewData, UIDrawCommandBuffer& result)
	{
		const UIViewElementData* root = viewData.getRoot();
		return root != nullptr && appendElement(*root, result);
	}

	bool UIDrawCommandGenerator::appendElement(const UIViewElementData& element, UIDrawCommandBuffer& result)
	{
		const UILayoutRect& rect = element.getLayoutData()._resolvedRect;
		const UIRenderData& renderData = element.getRenderData();
		if (hasFlag(renderData._flags, EUIRenderFlags::HasBackgroundColor) && rect._width > 0.0f && rect._height > 0.0f)
		{
			if (result._count == kMaxUIQuadCount)
			{
				if (result._overflow == false)
					::OutputDebugStringA("Warning: UI quad capacity exceeded. Remaining UI quads are skipped.\n");
				result._overflow = true;
			}
			else
			{
				const uint32 id = result._count++;
				result._quads[id]._rect[0] = rect._x;
				result._quads[id]._rect[1] = rect._y;
				result._quads[id]._rect[2] = rect._width;
				result._quads[id]._rect[3] = rect._height;
				const sRGB& color = renderData._backgroundColor;
				// The UI shader writes to the UNorm target in sRGB space.
				result._arguments[id]._color[0] = static_cast<float>(color._r) / 255.0f;
				result._arguments[id]._color[1] = static_cast<float>(color._g) / 255.0f;
				result._arguments[id]._color[2] = static_cast<float>(color._b) / 255.0f;
				result._arguments[id]._color[3] = static_cast<float>(color._a) / 255.0f;
				result._commands[id]._quadId = id;
				result._commands[id]._argumentId = id;
			}
		}

		for (const UIViewElementData* child : element.getChildren())
		{
			if (child == nullptr || appendElement(*child, result) == false)
				return false;
		}
		return true;
	}
}