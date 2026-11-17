#pragma once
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
		inline bool isValid() const { return _manager != nullptr && _completionValue != 0; }

	private:
		RhiUploadTicket(const RhiUploadManager* manager, uint64 completionValue);

	private:
		const RhiUploadManager* _manager = nullptr;
		uint64 _completionValue = 0;
	};
}
