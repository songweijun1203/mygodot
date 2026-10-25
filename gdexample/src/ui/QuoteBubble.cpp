#include "QuoteBubble.h"
#include "UiQuote.h"

class QuoteBubble::Internal{
public:
    sptr<UiQuote> quote;
    wptr<ISprite> sprite;
};

QuoteBubble::QuoteBubble():mData(new Internal)
{
}

QuoteBubble::~QuoteBubble()
{
}

sptr<IUiComponent> QuoteBubble::GetUiComponent() const
{
    return mData->quote;
}

void QuoteBubble::CreateUiComponent()
{
    mData->quote = makeShareObject<UiQuote>();
    mData->quote->CreateGdNode("res://engine/ui/UiQuote.tscn");
    mData->quote->BindVariantNodes();
    auto ui_quote = mData->quote;
      auto msg = ui_quote->GetChildUiNode(UiQuoteNodeType::labelMsg);
            auto des = ui_quote->GetChildUiNode(UiQuoteNodeType::labelDes);
            msg->SetText("quote msg");
            des->SetText("sprite quote des");
            //ui_quote->GetUiNode()->SetPosition(XVec2{100,100});

    //临时测试
}

void QuoteBubble::SetSprite(sptr<ISprite> sprite)
{
    mData->sprite = sprite;
}

sptr<ISprite> QuoteBubble::GetSprite() const
{
    return mData->sprite.lock();
}
