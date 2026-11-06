#pragma once

#include "IReflectObjectManager.h"

namespace keyh
{
	class IReflectObjectImporter : public IReflectObjectManager
	{
	protected:
		IReflectObjectImporter(
			const Vector<StaticStringA>& reflectObjectDirectories
			, const utf8* forceRebuildCommandLineName
		);
		IReflectObjectImporter(
			const Vector<StaticStringA>& reflectObjectDirectories
			, const utf8* forceRebuildCommandLineName
			, EBackendType backendType
		);
		virtual ~IReflectObjectImporter() override = default;

	public:
		static bool isRawFileImportRequired(
			const utf8* binaryFilePath
			, const utf8* rawFilePath
			, const bool isForceRebuildEnabled
		);

	private:
		void prepareBinaryDirectories();
		void prepareBinaryDirectories(EBackendType backendType);
		void prepareForceRebuildFlag(const utf8* forceRebuildCommandLineName);

	protected:
		template<typename RawType, typename BinaryType>
		void importReflectObjectFile(
			const StaticStringA& directoryPath
			, const utf8* fileName
			, const utf8* rawExtenstion
			, const utf8* binaryExtension
		);

		template<typename RawType, typename BinaryType>
		void importReflectObjectFiles(
			const utf8* fileName
			, const utf8* rawExtenstion
			, const utf8* binaryExtension
		);

		template<typename RawType, typename BinaryType>
		void importReflectObjectFiles(
			const utf8* rawExtenstion
			, const utf8* binaryExtension
		);

	protected:
		bool _forceRebuildEnabled = false;
	};
}
#include "IReflectObjectImporter.hpp"
