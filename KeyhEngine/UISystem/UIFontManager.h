#pragma once
#include "IReflectObjectLoader.h"
#include "UIFontData.h"


namespace keyh
{
	class IRhiDevice;
	class RhiUploadManager;

	struct REFLECTIVE(UIFontCodePointRange)
	{
		KEYH_REFLECT_DECLARE_BODY(UIFontCodePointRange)

		KEYH_REFLECT_PROPERTY(PropertyName = "Min")
		uint32 _min = 0;
		KEYH_REFLECT_PROPERTY(PropertyName = "Max")
		uint32 _max = 0;
	};

	class REFLECTIVE(UIFontEntry)
	{
		KEYH_REFLECT_DECLARE_BODY(UIFontEntry)

	public:
		KEYH_REFLECT_PROPERTY(PropertyName = "File")
		StaticStringA _file;
		KEYH_REFLECT_PROPERTY(PropertyName = "Range")
		UIFontCodePointRange _range;
		KEYH_REFLECT_PROPERTY(PropertyName = "PixelsPerEm")
		float _pixelsPerEm = 48.0f;
		KEYH_REFLECT_PROPERTY(PropertyName = "DistanceRange")
		float _distanceRange = 4.0f;
		KEYH_REFLECT_PROPERTY(PropertyName = "AtlasWidth")
		uint32 _atlasWidth = 512;
	};

	using UIFontEntryMap = HashMap<FlyweightStringA, Ptr<UIFontEntry>>;

	class REFLECTIVE(UIFontRegister)
	{
		KEYH_REFLECT_DECLARE_BODY(UIFontRegister)

	public:
		KEYH_REFLECT_PROPERTY(PropertyName = "Fonts")
		UIFontEntryMap _fonts;
	};

	class UIFontManager : public JsonReflectObjectLoader
	{
	public:
		UIFontManager(IRhiDevice* device, RhiUploadManager* uploadManager);
		~UIFontManager() override;
		REMOVE_COPY(UIFontManager);
		REMOVE_MOVE(UIFontManager);

	public:
		const UIFontData* getFont(const FlyweightStringA& name) const;

	private:
		void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;
		bool loadFonts(IRhiDevice* device, RhiUploadManager* uploadManager);

	private:
		UIFontEntryMap								_entries;
		HashMap<FlyweightStringA, Ptr<UIFontData>>	_fonts;
	};
}

#include "generated/UIFontManager.reflect_generated.inl"
