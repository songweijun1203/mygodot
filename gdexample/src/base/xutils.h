#pragma once

#include "spx_api.h"
#include "mytype.h"

#include <string>

namespace xutils
{
    inline spx_api::GdString ToGdString(const std::string &str)
    {
        // GdString is a borrowed UTF-8 pointer for SPX input parameters.
        return str.c_str();
    }

    inline spx_api::GdVec2 ToGdVec2(const XVec2 &pos)
    {
        spx_api::GdVec2 a;
        a.x = pos.x;
        a.y = pos.y;
        return a;
    }

    inline spx_api::GdVec3 ToGdVec3(const XVec3 &pos)
    {
        spx_api::GdVec3 a;
        a.x = pos.x;
        a.y = pos.y;
        a.z = pos.z;
        return a;
    }

    inline spx_api::GdVec4 ToGdVec4(const XVec4 &pos)
    {
        spx_api::GdVec4 a;
        a.x = pos.x;
        a.y = pos.y;
        a.z = pos.z;
        a.w = pos.w;
        return a;
    }

    inline spx_api::GdColor ToGdColor(const XVec4 &pos)
    {
        spx_api::GdColor a;
        a.r = pos.x;
        a.g = pos.y;
        a.b = pos.z;
        a.a = pos.w;
        return a;
    }


    inline XVec2 ToXVec2(const spx_api::GdVec2 &value)
    {
        return XVec2{value.x, value.y};
    }

    inline XVec3 ToXVec3(const spx_api::GdVec3 &value)
    {
        return XVec3{value.x, value.y,value.z};
    }

    inline XVec4 ToXVec4(const spx_api::GdVec4 &value)
    {
        return XVec4{value.x, value.y,value.z,value.w};
    }

} // namespace xutils
