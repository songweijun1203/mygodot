#include "TextBubble.h"
#include "UiSay.h"
class TextBubble::Internal{
public:
    sptr<UiSay> say;
    wptr<ISprite> sprite;
};

TextBubble::TextBubble():mData(new Internal)
{
}

TextBubble::~TextBubble()
{
}

sptr<IUiComponent> TextBubble::GetUiComponent() const
{
    return mData->say;
}

void TextBubble::CreateUiComponent()
{
     {
        mData->say = makeShareObject<UiSay>();
        if (mData->say->CreateGdNode("res://engine/ui/UiSay.tscn"))
        {
            auto ui_say = mData->say->asDerived<UiSay>();

            ui_say->BindVariantNodes();
            auto leftSay = ui_say->GetChildUiNode(UiSayLeftOrRight::left, UiSayOrThink::say);
            auto leftThink = ui_say->GetChildUiNode(UiSayLeftOrRight::left, UiSayOrThink::think);
            auto left_bubble = ui_say->GetVariantRoot(UiSayLeftOrRight::left, UiSayOrThink::say);
            auto rightSay = ui_say->GetChildUiNode(UiSayLeftOrRight::right, UiSayOrThink::say);
            auto rightThink = ui_say->GetChildUiNode(UiSayLeftOrRight::right, UiSayOrThink::think);
            auto right_bubble = ui_say->GetVariantRoot(UiSayLeftOrRight::right, UiSayOrThink::say);

            left_bubble->SetVisible(true);
            right_bubble->SetVisible(true);

            leftSay->SetText("left say");
            rightSay->SetText("right say");
            leftThink->SetText("left think");
            rightThink->SetText("right think");

            //mData->say->GetUiNode()->SetPosition(XVec2{300, 300});
        }
    }
}

void TextBubble::SetSprite(sptr<ISprite> sprite)
{
    mData->sprite =sprite;
}

sptr<ISprite> TextBubble::GetSprite() const
{
    return mData->sprite.lock();
}
