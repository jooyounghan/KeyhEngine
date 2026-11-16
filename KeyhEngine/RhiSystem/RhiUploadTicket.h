#pragma once
#include "TypeCommon.h"

namespace keyh
{
	class RhiUploadManager;

	class RhiUploadTicket
	{
		friend class RhiUploadManager;

	public:
		RhiUploadTicket() = default;

	public:
		bool isComplete() const;
		bool isValid() const { return _manager != nullptr && _completionValue != 0; }

	private:
		RhiUploadTicket(const RhiUploadManager* manager, uint64 completionValue)
			: _manager(manager)
			, _completionValue(completionValue)
		{}

	private:
		const RhiUploadManager* _manager = nullptr;
		uint64 _completionValue = 0;
	};
}
