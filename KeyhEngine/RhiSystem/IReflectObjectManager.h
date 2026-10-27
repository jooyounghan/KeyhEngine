#pragma once
#include "RuntimeBuilder.h"

namespace keyh
{
	class IReflectObjectManager
	{
	protected:
		IReflectObjectManager(
			const Vector<StaticStringA>& reflectObjectDirectories
			, const utf8* forceRebuildCommandLineName
		);
		virtual ~IReflectObjectManager() = default;

	protected:
		static StaticStringA getBinaryDirectoryPath(const StaticStringA& directoryPath);
		static StaticStringA getBinaryFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* binaryExtension);
		static StaticStringA getRawFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* rawExtension);

	private:
		void prepareReflectObjectDirectories();
		void prepareForceRebuildFlag(const utf8* forceRebuildCommandLineName);

	private:
		template<typename RawType, typename BinaryType>
		void importReflectObjectFile(
			const StaticStringA& directoryPath
			, const utf8* fileName
			, const utf8* rawExtenstion
			, const utf8* binaryExtension
		);

		template<typename ReflectObjectType>
		void importReflectObjectFile(
			const StaticStringA& directoryPath
			, const utf8* fileName
			, const utf8* rawExtenstion
			, const utf8* binaryExtension
		);

	protected:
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
		template<typename ReflectObjectType>
		inline void importReflectObjectFiles(
			const utf8* fileName
			, const utf8* rawExtenstion
			, const utf8* binaryExtension
		);

		template<typename ReflectObjectType>
		void importReflectObjectFiles(
			const utf8* rawExtenstion
			, const utf8* binaryExtension
		);
	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) = 0;

	protected:
		bool					_forceRebuildEnabled = false;
		Vector<StaticStringA>	_reflectObjectDirectories;
	};
}
#include "IReflectObjectManager.hpp"
