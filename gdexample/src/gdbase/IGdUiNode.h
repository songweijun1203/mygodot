#pragma once

#include "base/DataObject.h"

class IGdUiNode:public XBaseObject{
public:
    virtual Object_t GetId() const =0;
    virtual void SetId(Object_t id) = 0;

    virtual void SetVisible(bool visible) =0;
    virtual void SetText(const std::string& text) = 0;
    virtual void SetScale(const XVec2& scale) = 0;
    virtual XVec2 GetScale()const=0;
    virtual XVec2 GetCanvasScale()const=0;
    // 屏幕像素坐标 → 本节点父级坐标系（SetPosition 的单位）。
    // 完整逆变换：平移/旋转/缩放及节点自身 scale 均正确，优于"除 canvas_scale"简化式。
    virtual XVec2 ScreenToParent(const XVec2 &screen_pos) const = 0;
    virtual float SetTextMaxWidth(const std::string& text,float width) =0;
    virtual void SetPosition(const XVec2& scale) =0;
    virtual XVec2 GetPosition() const =0;

    virtual bool DeleteLater() =0;
};