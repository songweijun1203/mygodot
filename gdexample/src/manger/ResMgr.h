#pragma once

#include "base/IManger.h"

#include <cstdint>
#include <string>
#include <vector>

struct AnimationFrameDesc
{
    std::string path;
    int64_t bitmap = 1;
    XVec2 offset{};
};

class ResMgr : public BaseManger
{
public:
    /**
     * @brief 注册由多张独立图片组成的精灵动画。
     *
     * @param sprite_type 精灵类型名，播放动画的精灵必须设置相同的类型名。
     * @param animation_name 动画名，传给 PlayAnimation() 使用。
     * @param frames 按播放顺序排列的动画帧。
     * @param fps 每秒播放帧数。
     */
    void RegisterAnimation(
        const std::string &sprite_type,
        const std::string &animation_name,
        const std::vector<AnimationFrameDesc> &frames,
        int64_t fps);
};
