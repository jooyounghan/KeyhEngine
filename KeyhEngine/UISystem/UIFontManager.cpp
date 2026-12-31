#include "UISystemPch.h"
#include "UIFontManager.h"
#include "UIConstant.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(UIFontCodePointRange);
	KEYH_REFLECT_DEFINE_BODY(UIFontEntry);
	KEYH_REFLECT_DEFINE_BODY(UIFontRegister);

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
	{
		importReflectObjectFiles<UIFontRegister>(
			kUIFontRegisterFileName
			, kUIJsonExtension
		);

		if (device == nullptr || uploadManager == nullptr)
			return;

		bool initialized = loadFonts(device, uploadManager);
		KEYH_ASSERT_DEV(initialized, "Failed to initialize UIFontManager.");
	}

	bool UIFontManager::loadFonts(IRhiDevice* device, RhiUploadManager* uploadManager)
	{
		if (_entries.empty())
			return false;

		for (const HashBucket<FlyweightStringA, Ptr<UIFontEntry>>& bucket : _entries)
		{
			const UIFontEntry* entry = bucket.value().get();
			Vector<uint32> codePoints;
			if (entry == nullptr || entry->_file.length() == 0 || expandCodePointRange(entry->_range, codePoints) == false)
				return false;

			Ptr<UIFontData> font;
			for (const StaticStringA& directory : _reflectObjectDirectories)
			{
				font = UIFontData::loadFromFile(directory, entry->_file.c_str(), "");
				if (font != nullptr)
					break;
			}

			if (font == nullptr)
				return false;

			if (font->initialize(codePoints.data()
				, codePoints.size()
				, device
				, uploadManager
				, entry->_pixelsPerEm
				, entry->_distanceRange
				, entry->_atlasWidth) == false)
				return false;

			_fonts.insert(bucket.key(), keyh::move(font));
		}
		return true;
	}

	UIFontManager::~UIFontManager() = default;

	const UIFontData* UIFontManager::getFont(const FlyweightStringA& name) const
	{
		HashMap<FlyweightStringA, Ptr<UIFontData>>::ConstFindResult result = _fonts.find(name);
		return result.isFound() ? result.value()->get() : nullptr;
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
			if (_entries.find(bucket.key()).isFound())
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate font name [%s].", bucket.key().c_str());
				continue;
			}
			_entries.insert(bucket.key(), keyh::move(bucket.value()));
		}
	}
}

#include "generated/UIFontManager.reflect_generated.cpp.inl"
