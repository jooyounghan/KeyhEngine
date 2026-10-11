#pragma once

namespace keyh
{
	class BaseDataManager
	{
	protected:
		BaseDataManager(const utf8* forceRebuildCommandLineName, const utf8* registryFileName);
		
	protected:
		static const utf8* getBinaryExtension();
		static const utf8* getJsonExtension();
		static const utf8* getMaterialLayoutExtension();
		static const utf8* getMaterialSourceExtension();
		static const utf8* getShaderCacheExtension();
		static const utf8* getShaderExtension();

	public:
		virtual void initialize();

	protected:
		const Vector<StaticStringA>& getResourceDirectoryPaths() const;
		virtual bool isForceRebuildEnabled() const;

	protected:
		StaticStringA getBinaryDirectoryPath(const StaticStringA& directoryPath);
		StaticStringA getRegistryBinaryPath(const StaticStringA& directoryPath, const utf8* binaryExtension);
		StaticStringA getBinaryFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* binaryExtension);
		StaticStringA getBackendBinaryDirectoryPath(const StaticStringA& directoryPath, const StaticStringA& backendName);

	protected:
		virtual void prepareResourceDirectoryPaths();
		virtual void prepareForceBuildFlag();

	protected:
		template <typename DataType, typename DerivedType, void (DerivedType::*CreateFromRawFunction)(const StaticStringA&, DataType&), void (DerivedType::*ImportFunction)(const StaticStringA&, DataType&)>
		void importDataFiles();

		template <typename DataType, typename DerivedType, void (DerivedType::*CreateFromRawFunction)(const StaticStringA&, DataType&)>
		void loadDataFile(const StaticStringA& binaryPath, const StaticStringA& rawPath, DataType* data);

	private:
		virtual void collectResourceDirectoryPaths(Vector<StaticStringA>& directoryPaths) = 0;
		virtual bool isRawDataSupported() const = 0;

	private:
		const utf8*				_forceRebuildCommandLineName = nullptr;
		const utf8*				_registryFileName = nullptr;
		bool					_forceRebuildEnabled = false;
		Vector<StaticStringA>	_resourceDirectoryPaths;
	};
}

#include "BaseDataManager.hpp"
