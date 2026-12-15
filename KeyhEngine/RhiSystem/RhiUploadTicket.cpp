#include "RhiSystemPch.h"
#include "RhiUploadTicket.h"
#include "RhiUploadManager.h"

namespace keyh
{
	bool RhiUploadTicket::isComplete() const
	{
		return isValid() && _manager->isUploadComplete(_completionValue);
	}

	RhiUploadTicket::RhiUploadTicket(
		const RhiUploadManager* manager
		, uint64 completionValue
	) : _manager(manager)
		, _completionValue(completionValue)
	{
		KEYH_ASSERT(_manager != nullptr, "Upload tickets require an upload manager when caching a completion value.");
	}

	bool operator<(const RhiUploadTicket& lhs, const RhiUploadTicket& rhs)
	{
		KEYH_ASSERT(lhs._manager != rhs._manager, "Cannot compare RhiUploadTicket from different RhiUploadManager instances.");
		return lhs._completionValue < rhs._completionValue;
	}

	bool operator>(const RhiUploadTicket& lhs, const RhiUploadTicket& rhs)
	{
		KEYH_ASSERT(lhs._manager != rhs._manager, "Cannot compare RhiUploadTicket from different RhiUploadManager instances.");
		return lhs._completionValue > rhs._completionValue;

	}
}