#include "UISystemPch.h"
#include "UIFontManager.h"
#include "UIFontResource.h"
#include "../RenderSystem/RawResourceLoader.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(UIFontCodePointRange);
	KEYH_REFLECT_DEFINE_BODY(UIFontEntry);
	KEYH_REFLECT_DEFINE_BODY(UIFontRegister);

	class UIFontFileLoader : public RawResourceLoader<UIFontData>
	{
	public:
		UIFontFileLoader() : RawResourceLoader<UIFontData>("Font", "") {}

	private:
		bool onResourceLoad(const FlyweightStringA& name, UIFontData* resource) override { return resource != nullptr; }
		void onResourceUnload(const FlyweightStringA& name, UIFontData* resource) override {}
	};

	struct UIFontRecord
	{
		explicit UIFontRecord(ResourceHandle<UIFontData>&& handle) : _handle(keyh::move(handle)) {}
		ResourceHandle<UIFontData> _handle;
		UIFontResource _resource;
	};

	class UIFontManagerData
	{
	public:
		UIFontFileLoader _loader;
		UIFontEntryMap _entries;
		HashMap<FlyweightStringA, Ptr<UIFontRecord>> _fonts;
		bool _initialized = false;
	};

	static Vector<StaticStringA> getFontDirectories()
	{
		Vector<StaticStringA> directories;
		const Vector<StringViewA>& paths = ResourcePathManager::getInstance().getOrderedResourcePaths();
		for (const StringViewA& path : paths)
		{
			StaticBufferA<kMaxPathLength> directory;
			directory.format("%s\\Font", path.c_str());
			directories.push_back(StaticStringA(directory.getBuffer(), directory.size()));
		}
		return directories;
	}

	static bool expandCodePointRange(const UIFontCodePointRange& range, Vector<uint32>& codePoints)
	{
		if (range._min > range._max || range._max > 0x10FFFF)
			return false;

		for (uint32 codePoint = range._min; codePoint <= range._max; ++codePoint)
		{
			// Surrogate values are not Unicode scalar values.
			if (codePoint < 0xD800 || codePoint > 0xDFFF)
				codePoints.push_back(codePoint);
		}
		return codePoints.empty() == false;
	}
	UIFontManager::UIFontManager(IRhiDevice* device, RhiUploadManager* uploadManager)
		: JsonReflectObjectLoader(getFontDirectories())
		, _data(makePtr<UIFontManagerData>())
	{
		if (device == nullptr || uploadManager == nullptr)
			return;
		for (const StaticStringA& directory : _reflectObjectDirectories)
		{
			const StaticStringA path = getRawFilePath(directory.c_str(), "FontRegister", ".json");
			if (FileUtil::isFileExist(path.c_str()) && importReflectObjectFile<UIFontRegister>(directory, "FontRegister", ".json") == false)
				return;
		}
		if (_data->_entries.empty())
			return;

		for (const HashBucket<FlyweightStringA, Ptr<UIFontEntry>>& bucket : _data->_entries)
		{
			const UIFontEntry* entry = bucket.value().get();
			Vector<uint32> codePoints;
			if (entry == nullptr || entry->_file.length() == 0 || expandCodePointRange(entry->_range, codePoints) == false)
				return;

			ResourceHandle<UIFontData> handle = _data->_loader.requestResource(FlyweightStringA(entry->_file.c_str()));
			if (handle.isValid() == false)
				return;
			Ptr<UIFontRecord> record = makePtr<UIFontRecord>(keyh::move(handle));
			if (record->_resource.initialize(*record->_handle.get(), codePoints.data(), codePoints.size(),
				device, uploadManager, entry->_pixelsPerEm, entry->_distanceRange, entry->_atlasWidth) == false)
				return;
			_data->_fonts.insert(bucket.key(), keyh::move(record));
		}
		_data->_initialized = true;
	}

	UIFontManager::~UIFontManager() = default;

	bool UIFontManager::isInitialized() const
	{
		return _data->_initialized;
	}

	const UIFontResource* UIFontManager::getFont(const FlyweightStringA& name) const
	{
		const UIFontManagerData* data = _data.get();
		if (data->_initialized == false)
			return nullptr;
		HashMap<FlyweightStringA, Ptr<UIFontRecord>>::ConstFindResult result = data->_fonts.find(name);
		return result.isFound() ? &result.value()->get()->_resource : nullptr;
	}

	void UIFontManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		if (reflectObject == nullptr)
			return;
		UIFontRegister* registry = static_cast<UIFontRegister*>(reflectObject);
		for (HashBucket<FlyweightStringA, Ptr<UIFontEntry>>& bucket : registry->_fonts)
		{
			if (_data->_entries.find(bucket.key()).isFound())
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate font name [%s].", bucket.key().c_str());
				continue;
			}
			_data->_entries.insert(bucket.key(), keyh::move(bucket.value()));
		}
	}
}

#include "generated/UIFontManager.reflect_generated.cpp.inl"