#pragma once

#include "UIViewData.h"

namespace keyh
{
	inline constexpr uint32 kMaxUIQuadCount = 4096;

	struct UIQuadData
	{
		float _rect[4] = {};
	};

	struct UIDrawArgument
	{
		float _color[4] = {};
	};

	struct UIDrawCommand
	{
		uint32 _quadId = 0;
		uint32 _argumentId = 0;
	};

	struct UIDrawCommandBuffer
	{
		StaticArray<UIQuadData, kMaxUIQuadCount> _quads;
		StaticArray<UIDrawArgument, kMaxUIQuadCount> _arguments;
		StaticArray<UIDrawCommand, kMaxUIQuadCount> _commands;
		uint32 _count = 0;
		bool _overflow = false;

		void clear();
	};

	class UIDrawCommandGenerator
	{
	public:
		static bool append(const UIViewData& viewData, UIDrawCommandBuffer& result);

	private:
		static bool appendElement(const UIViewElementData& element, UIDrawCommandBuffer& result);
	};
}