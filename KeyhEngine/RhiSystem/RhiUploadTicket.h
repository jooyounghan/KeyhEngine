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

	public:
		friend bool operator<(const RhiUploadTicket& lhs, const RhiUploadTicket& rhs);
		friend bool operator>(const RhiUploadTicket& lhs, const RhiUploadTicket& rhs);

	private:
		const RhiUploadManager* _manager = nullptr;
		uint64 _completionValue = 0;
	};
}
