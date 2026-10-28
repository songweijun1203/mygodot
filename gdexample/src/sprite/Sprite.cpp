#include "Sprite.h"
#include "DataManger.h"
#include "manger/SpriteMgr.h"
#include "other/GdAudio.h"
#include "ui/QuoteBubble.h"
#include "ui/TextBubble.h"
#include "other/GdPen.h"

class Sprite::Internal
{
public:
    sptr<IGdSprite> gdsprite;
    sptr<IGdAudio> audio;
    sptr<IGdPen> gdpen;
    sptr<QuoteBubble> quoteBubble;
    sptr<TextBubble> textBubble;
};
Sprite::Sprite(const std::string &n) : ISprite(n), mData(new Internal)
{
}

Sprite::~Sprite()
{
}

sptr<IGdSprite> Sprite::GetOrCreateGdSprite(const SpriteType &type)
{
    if (!mData->gdsprite)
    {
        mData->gdsprite = makeShareObject<GdSprite>();
        mData->gdsprite->CreateSprite(type);
    }
    return mData->gdsprite;
}

sptr<IGdSprite> Sprite::GetGdSprite()
{
    return mData->gdsprite;
}

sptr<IGdPen> Sprite::GetOrCreatePen()
{
    if (!mData->gdpen)
    {
        auto pen = makeShareObject<GdPen>();
        mData->gdpen = pen;
        pen->CreatePen();
        // pen->SetPenColor(1,0,0,1);
        // pen->SetPenSize(10);
        // pen->DrawPolygons({XVec2{100,0},{XVec2{200,200}}});
    }
    return mData->gdpen;
}

sptr<IGdPen> Sprite::GetPen()
{
    return mData->gdpen;
}

sptr<IGdAudio> Sprite::GetOrCreateAudio()
{
    if (!mData->audio)
    {
        mData->audio = makeShareObject<GdAudio>();
        mData->audio->CreateAudio(); // 向引擎申请音频组，之后播放才有效
    }
    return mData->audio;
}

sptr<IGdAudio> Sprite::GetAudio()
{
    return mData->audio;
}

sptr<IBubbleBase> Sprite::GetOrCreateTextBubble()
{
    if (!mData->textBubble)
    {
        mData->textBubble = makeShareObject<TextBubble>();
        mData->textBubble->SetSprite(asDerived<Sprite>());
        mData->textBubble->CreateUiComponent();
    }
    return mData->textBubble;
}

sptr<IBubbleBase> Sprite::GetTextBubble()
{
    return mData->textBubble;
}

sptr<IBubbleBase> Sprite::GetOrCreateQuoteBubble()
{
    if (!mData->quoteBubble)
    {
        mData->quoteBubble = makeShareObject<QuoteBubble>();
        mData->quoteBubble->SetSprite(asDerived<Sprite>());
        mData->quoteBubble->CreateUiComponent();
    }
    return mData->quoteBubble;
}

sptr<IBubbleBase> Sprite::GetQuoteBubble()
{
    return mData->quoteBubble;
}
