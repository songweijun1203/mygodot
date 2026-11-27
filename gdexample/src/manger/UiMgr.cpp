#include "UiMgr.h"
#include "spx_api.h"
#include "base/xutils.h"

Object_t UiMgr::CreateUiNode(const std::string &path)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    if (api.ui_create_node == nullptr)
    {
        return 0;
    }

    spx_api::GdObj obj = 0;
    api.ui_create_node(
        xutils::ToGdString(path), &obj);
    return obj;
}

Object_t UiMgr::BindNode(Object_t parentId, const std::string &relative_path)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    spx_api::GdObj obj = 0;
    api.ui_bind_node(parentId, xutils::ToGdString(relative_path), &obj);
    return obj;
}

void UiMgr::SetText(Object_t object_id, const std::string &text)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    spx_api::GdObj obj = 0;
    api.ui_set_text(object_id, xutils::ToGdString(text));
}

float UiMgr::SetTextMaxWidth(Object_t object_id, const std::string &text, float width)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    spx_api::GdFloat w;
    api.ui_set_text_max_width(object_id, xutils::ToGdString(text), width, &w);
    return w;
}

void UiMgr::SetListItems(Object_t object_id, const std::string &label,
                         const std::vector<std::string> &items, const XVec4 &color)
{
    if (object_id == 0)
    {
        return;
    }

    auto &api = spx_api::GDExtensionInterface::get_instance();
    if (api.ui_set_list_items == nullptr)
    {
        return;
    }

    // GdArray is a borrowed ABI view. The backing strings and pointer array
    // only need to stay alive until the synchronous SPX call returns.
    std::vector<spx_api::GdString> values;
    values.reserve(items.size());
    for (const auto &item : items)
    {
        values.push_back(xutils::ToGdString(item));
    }

    spx_api::GdArrayInfo array_info{
        static_cast<int32_t>(values.size()),
        spx_api::GD_ARRAY_TYPE_STRING,
        values.empty() ? nullptr : values.data()};

    api.ui_set_list_items(
        object_id,
        xutils::ToGdString(label),
        &array_info,
        xutils::ToGdColor(color));
}

void UiMgr::SetVisible(Object_t object_id, bool visible)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    api.ui_set_visible(object_id, visible);
}

void UiMgr::SetFontSize(Object_t object_id, int64_t size)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    api.ui_set_font_size(object_id, size);
}

void UiMgr::SetScale(Object_t object_id, const XVec2 &scale)
{
    if (object_id == 0)
    {
        return;
    }

    auto &api = spx_api::GDExtensionInterface::get_instance();
    if (api.ui_set_scale != nullptr)
    {
        api.ui_set_scale(object_id, xutils::ToGdVec2(scale));
    }
}

XVec2 UiMgr::GetScale(Object_t object_id)
{
    if (object_id == 0)
    {
        return {};
    }

    auto &api = spx_api::GDExtensionInterface::get_instance();
    if (api.ui_get_scale != nullptr)
    {
        spx_api::GdVec2 ret_value;
        api.ui_get_scale(object_id, &ret_value);
        return XVec2{ret_value.x, ret_value.y};
    }
    return {};
}

XVec2 UiMgr::GetCanvasScale(Object_t object_id)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    spx_api::GdVec2 ret_value;
    api.ui_get_canvas_scale(object_id, &ret_value);
    return XVec2{ret_value.x, ret_value.y};
}

XVec2 UiMgr::ScreenToParent(Object_t object_id, const XVec2 &screen_pos)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    spx_api::GdVec2 ret_value;
    api.ui_screen_to_parent(object_id, xutils::ToGdVec2(screen_pos), &ret_value);
    return XVec2{ret_value.x, ret_value.y};
}

void UiMgr::SetPosition(Object_t object_id, const XVec2 &position)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    api.ui_set_position(object_id,xutils::ToGdVec2(position));
}

XVec2 UiMgr::GetPosition(Object_t object_id) const
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    spx_api::GdVec2 ret_value;
    api.ui_get_position(object_id, &ret_value);
    return XVec2{ret_value.x, ret_value.y};
}

bool UiMgr::DeleteUiNode(Object_t object_id) const
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    spx_api::GdBool ret;
    api.ui_destroy_node(object_id,&ret);
    return ret;
}
