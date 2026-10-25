#pragma once

#include "DataObject.h"

class IUiComponent;
class ISprite;
class IBubbleBase:public XBaseObject{
public:
    virtual sptr<IUiComponent> GetUiComponent() const= 0;
    virtual void CreateUiComponent()=0;
    virtual sptr<ISprite> GetSprite() const =0;
    virtual void SetSprite(sptr<ISprite> sprite)=0;
};