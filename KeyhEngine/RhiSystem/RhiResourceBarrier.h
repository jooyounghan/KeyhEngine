#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiBuffer;
	class IRhiTexture;

#pragma region ResourceBarrierTarget
	enum class EResourceBarrierTarget : uint8
	{
		Buffer,
		Texture
	};
#pragma endregion

#pragma region RhiResourceBarrier
	struct RhiResourceBarrier
	{
		EResourceBarrierType _type = EResourceBarrierType::Transition;

		struct TransitionBarrier
		{
			union
			{
				IRhiBuffer*  _buffer  = nullptr;
				IRhiTexture* _texture;
			};
			EResourceBarrierTarget _target       = EResourceBarrierTarget::Buffer;
			EResourceStateFlag         _stateBefore  = EResourceStateFlag::Common;
			EResourceStateFlag         _stateAfter   = EResourceStateFlag::Common;
			uint32                 _subresource  = 0xFFFFFFFF;
		} _transition;

		static RhiResourceBarrier transitionBuffer(IRhiBuffer* buffer, EResourceStateFlag before, EResourceStateFlag after, uint32 subresource = 0xFFFFFFFF)
		{
			RhiResourceBarrier barrier;
			barrier._type                       = EResourceBarrierType::Transition;
			barrier._transition._buffer         = buffer;
			barrier._transition._target         = EResourceBarrierTarget::Buffer;
			barrier._transition._stateBefore    = before;
			barrier._transition._stateAfter     = after;
			barrier._transition._subresource    = subresource;
			return barrier;
		}

		static RhiResourceBarrier transitionTexture(IRhiTexture* texture, EResourceStateFlag before, EResourceStateFlag after, uint32 subresource = 0xFFFFFFFF)
		{
			RhiResourceBarrier barrier;
			barrier._type                       = EResourceBarrierType::Transition;
			barrier._transition._texture        = texture;
			barrier._transition._target         = EResourceBarrierTarget::Texture;
			barrier._transition._stateBefore    = before;
			barrier._transition._stateAfter     = after;
			barrier._transition._subresource    = subresource;
			return barrier;
		}
	};
#pragma endregion
}
