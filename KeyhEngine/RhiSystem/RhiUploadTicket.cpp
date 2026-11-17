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
	{}
}