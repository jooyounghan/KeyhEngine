
namespace keyh
{
    KEYH_REFLECT_ENUM
    enum class EUIHorizontalAlignment : uint8
    {
        Undefined,
        Left,
        Center,
        Right,
        Stretch
    };

    KEYH_REFLECT_ENUM
    enum class EUIVerticalAlignment : uint8
    {
        Undefined,
        Top,
        Center,
        Bottom,
        Stretch
    };

    class REFLECTIVE(UIRectangle)
    {
        KEYH_REFLECT_DECLARE_BODY(UIRectangle)

    REFLECT_PRIVATE:
        KEYH_REFLECT_PROPERTY(PropertyName = "Left")
        float _left = 0.0f;

        KEYH_REFLECT_PROPERTY(PropertyName = "Top")
        float _top = 0.0f;

        KEYH_REFLECT_PROPERTY(PropertyName = "Right")
        float _right = 0.0f;

        KEYH_REFLECT_PROPERTY(PropertyName = "Bottom")
        float _bottom = 0.0f;
    };
}
#include "generated/UISystemPch.reflect_generated.inl"
