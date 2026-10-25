#pragma once
#include "base/IBubbleBase.h"
#include "base/IUiComponent.h"

class QuoteBubble : public IBubbleBase
{
public:
    QuoteBubble();
    ~QuoteBubble();

public:
    sptr<IUiComponent> GetUiComponent() const override;
    void CreateUiComponent() override;
    void SetSprite(sptr<ISprite> sprite) override;
    sptr<ISprite> GetSprite() const override;
private:
    class Internal;
    std::unique_ptr<Internal> mData;
};