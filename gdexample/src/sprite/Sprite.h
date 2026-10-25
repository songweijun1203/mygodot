#pragma once

#include "base/ISprite.h"
#include "GdSprite.h"

class Sprite : public ISprite
{
public:
    Sprite(const std::string& n);
    ~Sprite();
public:
    sptr<IGdSprite> GetOrCreateGdSprite(const SpriteType& type) override;
    sptr<IGdSprite> GetGdSprite() override;

    sptr<IGdPen> GetOrCreatePen() override;
    sptr<IGdPen> GetPen() override;

    sptr<IGdAudio> GetOrCreateAudio() override;
    sptr<IGdAudio> GetAudio() override;

    sptr<IBubbleBase> GetOrCreateTextBubble() override;
    sptr<IBubbleBase> GetTextBubble() override;

    sptr<IBubbleBase> GetOrCreateQuoteBubble() override;
    sptr<IBubbleBase> GetQuoteBubble() override;

protected:
    class Internal;
    std::unique_ptr<Internal> mData;
};