#pragma once

namespace keyh
{
	enum class EBackendType : uint8;

	class IReflectObjectManager
	{
	protected:
		IReflectObjectManager(const Vector<StaticStringA>& reflectObjectDirectories);
		virtual ~IReflectObjectManager() = default;

	protected:
		static StaticStringA getBinaryDirectoryPath(const utf8* directoryPath);
		static StaticStringA getBinaryFilePath(const utf8* directoryPath, const utf8* fileName, const utf8* binaryExtension);

	protected:
		static StaticStringA getBackendBinaryDirectoryPath(
			const StaticStringA& directoryPath
			, EBackendType backendType
		);
		static StaticStringA getBackendBinaryFilePath(
			const StaticStringA& directoryPath
			, const utf8* fileName
			, const utf8* fileExtension
			, EBackendType backendType
		);

	protected:
		static StaticStringA getRawFilePath(const utf8* directoryPath, const utf8* fileName, const utf8* rawExtension);

	protected:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) = 0;

	protected:
		Vector<StaticStringA>	_reflectObjectDirectories;
	};

}
#include "IReflectObjectManager.hpp"
