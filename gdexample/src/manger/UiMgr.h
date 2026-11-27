#pragma once

#include "base/IManger.h"
#include <set>
#include <vector>

class UiMgr : public BaseManger {
    public:
    Object_t CreateUiNode(const std::string &path);
    Object_t BindNode(Object_t parentId, const std::string &relative_path);
    void SetText(Object_t object_id, const std::string &text);
    float SetTextMaxWidth(Object_t object_id, const std::string &text,float width);
    void SetListItems(Object_t object_id, const std::string &label,
                      const std::vector<std::string> &items, const XVec4 &color);
    void SetVisible(Object_t object_id,bool visible);
    void SetFontSize(Object_t object_id,int64_t size);
    void SetScale(Object_t object_id, const XVec2 &scale);
    XVec2 GetScale(Object_t);
    XVec2 GetCanvasScale(Object_t);
    // 屏幕像素 → 节点父级坐标系（SetPosition 可直接使用的单位）
    XVec2 ScreenToParent(Object_t, const XVec2 &screen_pos);
    void SetPosition(Object_t object_id,const XVec2& scale);
    XVec2 GetPosition(Object_t object_id) const ;

    bool DeleteUiNode(Object_t object_id) const;
};
