#include "ResMgr.h"

#include "base/xutils.h"
#include "spx_api.h"

#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include <algorithm>

void ResMgr::RegisterAnimation(const std::string &sprite_type, const std::string &animation_name, const std::vector<AnimationFrameDesc> &frames, int64_t fps)
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    if (api.res_create_animation == nullptr || sprite_type.empty() ||
        animation_name.empty() || frames.empty() || fps < 0)
    {
        return;
    }

    godot::Array json_frames;
    int64_t max_bitmap = 1;

    for (const auto &frame_desc : frames)
    {
        if (frame_desc.path.empty() || frame_desc.bitmap <= 0)
        {
            return;
        }

        godot::Array offset;
        offset.push_back(frame_desc.offset.x);
        offset.push_back(frame_desc.offset.y);

        godot::Dictionary frame;
        frame["path"] = godot::String(frame_desc.path.c_str());
        frame["bitmap"] = frame_desc.bitmap;
        frame["offset"] = offset;
        json_frames.push_back(frame);

        max_bitmap = std::max(max_bitmap, frame_desc.bitmap);
    }

    godot::Dictionary payload;
    payload["frames"] = json_frames;
    payload["max_bitmap"] = max_bitmap;

    const godot::CharString payload_utf8 = godot::JSON::stringify(payload).utf8();
    api.res_create_animation(
        xutils::ToGdString(sprite_type),
        xutils::ToGdString(animation_name),
        payload_utf8.get_data(),
        fps,
        false);
}
