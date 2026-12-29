#pragma once

#include "UILayout.h"

namespace keyh
{
	class IRhiCommandList;
	class RhiPipelineManager;

	class UIRenderer
	{
	public:
		explicit UIRenderer(const RhiPipelineManager* pipelineManager);
		bool draw(
			IRhiCommandList* commandList
			, const Vector<UILayoutElement>& elements
			, float viewportWidth
			, float viewportHeight
		) const;

	private:
		static bool readBackgroundColor(const UIViewElementData& element, float color[4]);
		const RhiPipelineManager* _pipelineManager = nullptr;
	};
}
