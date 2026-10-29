#include "InputMgr.h"
#include "spx_api.h"

XVec2 InputMgr::GetMousePos() const
{
    auto &api = spx_api::GDExtensionInterface::get_instance();
    spx_api::GdVec2 pos;
    api.input_get_global_mouse_pos(&pos);
    return XVec2{pos.x,pos.y};
}