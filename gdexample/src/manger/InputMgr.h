#pragma once

#include "base/IManger.h"


class InputMgr : public BaseManger
{
public:
    XVec2 GetMousePos() const;
};