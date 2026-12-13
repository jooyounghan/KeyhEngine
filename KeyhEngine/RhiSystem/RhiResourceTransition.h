#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiBuffer;
	class IRhiTexture;

#pragma region ResourceTransitionTarget
	enum class EResourceTransitionTarget : uint8
	{
		Buffer,
		Texture
	};
#pragma endregion

#pragma region RhiResourceTransition
	struct RhiResourceTransition
	{
		union
		{
			IRhiBuffer*  _buffer = nullptr;
			IRhiTexture* _texture;
		};
		EResourceTransitionTarget _target = EResourceTransitionTarget::Buffer;
		EResourceStateFlag _stateBefore = EResourceStateFlag::Common;
		EResourceStateFlag _stateAfter = EResourceStateFlag::Common;
		uint32 _subresource = 0xFFFFFFFF;

		static RhiResourceTransition transitionBuffer(IRhiBuffer* buffer, EResourceStateFlag before, EResourceStateFlag after, uint32 subresource = 0xFFFFFFFF)
		{
			RhiResourceTransition transition;
			transition._buffer = buffer;
			transition._target = EResourceTransitionTarget::Buffer;
			transition._stateBefore = before;
			transition._stateAfter = after;
			transition._subresource = subresource;
			return transition;
		}

		static RhiResourceTransition transitionTexture(IRhiTexture* texture, EResourceStateFlag before, EResourceStateFlag after, uint32 subresource = 0xFFFFFFFF)
		{
			RhiResourceTransition transition;
			transition._texture = texture;
			transition._target = EResourceTransitionTarget::Texture;
			transition._stateBefore = before;
			transition._stateAfter = after;
			transition._subresource = subresource;
			return transition;
		}
	};
#pragma endregion
}
