#include "Sprite.h"
#include "DataManger.h"
#include "manger/SpriteMgr.h"
#include "other/GdAudio.h"
#include "ui/QuoteBubble.h"
#include "ui/TextBubble.h"

class Sprite::Internal{
public:
    sptr<IGdSprite> gdsprite;
    sptr<IGdAudio> audio;
    sptr<IGdPen> gdpen;
    sptr<QuoteBubble> quoteBubble;
    sptr<QuoteBubble> textBubble;
};
Sprite::Sprite(const std::string &n):ISprite(n),mData(new Internal)
{
}

Sprite::~Sprite()
{
}

sptr<IGdSprite> Sprite::GetOrCreateGdSprite(const SpriteType& type)
{   
    if(!mData->gdsprite){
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
    if(!mData->gdpen){


    }
    return mData->gdpen;
}

sptr<IGdPen> Sprite::GetPen()
{
    return mData->gdpen;
}

sptr<IGdAudio> Sprite::GetOrCreateAudio()
{
    if(!mData->audio){
        mData->audio = makeShareObject<GdAudio>();
        mData->audio->CreateAudio();   // 向引擎申请音频组，之后播放才有效
    }
    return mData->audio;
}

sptr<IGdAudio> Sprite::GetAudio()
{
    return mData->audio;
}

sptr<IBubbleBase> Sprite::GetOrCreateTextBubble()
{
    // TODO: 文本气泡尚未接入；返回 nullptr 而非掉出函数尾（未定义行为）
    return nullptr;
}

sptr<IBubbleBase> Sprite::GetTextBubble()
{
    return mData->textBubble;
}

sptr<IBubbleBase> Sprite::GetOrCreateQuoteBubble()
{
    if(!mData->quoteBubble){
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
