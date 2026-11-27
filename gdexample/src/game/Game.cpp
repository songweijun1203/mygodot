#include "Game.h"

#include "gdexample.h"
#include "base/ISprite.h"
#include "DataManger.h"
#include "manger/SpriteMgr.h"
#include "manger/ResMgr.h"
#include "sprite/Sprite.h"
#include "ui/Monitor.h"
#include "ui/UiAsk.h"
#include "ui/UiSay.h"
#include "ui/UiQuote.h"
#include "other/GdAudio.h"
#include "camera/Camera.h"
#include "spx_api.h"
#include "other/GdPen.h"
#include "base/IBubbleBase.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/window.hpp>

#include <cmath>
#include <vector>

#include <iostream>

// 临时测试
std::vector<std::string> monitor_test_labels{
    {"SetScratchValueOnlyLabelValueText SetScratchValueOnlyLabelValueText"},
    {"test!"},
    {"helloworld"}};

enum class PlayerVisualState
{
    Idle,
    Walk,
    Up,
};

class Game::Internal
{
public:
    Internal()
    {
        camera = makeShareObject<Camera>();
        viewport_width = 0;
        viewport_height = 0;
    }

public:
    godot::Node *root;
    std::vector<sptr<ISprite>> sprites;
    sptr<Camera> camera;
    sptr<IUiComponent> monitor;
    sptr<IUiComponent> uiask;
    sptr<IUiComponent> uiSay;
    int64_t viewport_width;
    int64_t viewport_height;

    bool move_left = false;
    bool move_right = false;
    bool move_up = false;
    bool move_down = false;

    PlayerVisualState player_visual_state = PlayerVisualState::Idle;

    bool isMonitorInit = false;
};

Game::Game() : mData(new Game::Internal())
{
}

Game::~Game()
{
}

void Game::OnEngineStart(godot::Node *SpxEngineNode)
{
    initResource();

    mData->root = SpxEngineNode;
    {
        auto *settings = godot::ProjectSettings::get_singleton();

        const int64_t design_width = static_cast<int64_t>(
            settings->get_setting(
                "display/window/size/viewport_width",
                640));

        const int64_t design_height = static_cast<int64_t>(
            settings->get_setting(
                "display/window/size/viewport_height",
                360));
        mData->viewport_width = design_width;
        mData->viewport_height = design_height;
    }

    initPlayer();

    initAsk();

    // 使用碰撞形状判断触发器，不根据纹理透明像素判断重叠。
    auto &spx = spx_api::GDExtensionInterface::get_instance();
    if (spx.physics_set_collision_system_type != nullptr)
    {
        spx.physics_set_collision_system_type(false);
    }

    initBackGround();

    initEnamy();
}

void Game::OnEngineUpdate(float ddelta)
{
    auto player = GetSprite("player");
    if (!player || !player->GetGdSprite())
    {
        return;
    }
    // 相机跟随物理结算后的实际位置，碰撞时不会继续穿过障碍物。
    // 死区规则在 ICamera::Follow 里，人物只在死区外才拖着相机走。
    GetCamera()->Follow(ddelta);

    updatePlayerAnimation();

    initMonitor();

    updateBubble();
}

void Game::OnKeyPressed(int64_t key)
{
    // 键盘摁下
    // std::cout << "OnKeyPressed:" << key << std::endl;
    switch (static_cast<Keys>(key))
    {
    case Keys::left:
        mData->move_left = true;
        break;
    case Keys::right:
        mData->move_right = true;
        break;
    case Keys::up:
        mData->move_up = true;
        break;
    case Keys::down:
        mData->move_down = true;
        break;
    case Keys::space:
    {
        // 临时测试
        #if 0
        static int index = 1;
        auto m = mData->monitor->asDerived<Monitor>();
        auto root = m->GetChildUiNode(MonitorVariant::ScratchValueOnly, MonitorNodeType::root);
        auto label = m->GetChildUiNode(MonitorVariant::ScratchValueOnly, MonitorNodeType::value);
        auto cavans_scale = label->GetCanvasScale();

        auto w = (float)mData->viewport_width / cavans_scale.x;
        index = (index + 1) % 3;
        auto r_w = label->SetTextMaxWidth(monitor_test_labels[index], w - 4 - 18);
        #endif
    }
    break;
    case Keys::a:
    {
        // 颜色检测
        auto s1 = GetSprite("player")->GetGdSprite();
        auto s2 = GetSprite("player2")->GetGdSprite();
        auto ret = s1->TouchingSprite(s2, 0.05, true);
        std::cout << ret << std::endl;
    }
    break;
    default:
        // 大枚举输入分发：未认领按键有意忽略（a~z 等）
        break;
    }
}

void Game::OnKeyReleased(int64_t key)
{
    // 键盘释放
    // std::cout << "OnKeyReleased:" << key << std::endl;
    switch (static_cast<Keys>(key))
    {
    case Keys::left:
        mData->move_left = false;
        break;
    case Keys::right:
        mData->move_right = false;
        break;
    case Keys::up:
        mData->move_up = false;
        break;
    case Keys::down:
        mData->move_down = false;
        break;
    case Keys::space:
        // 空格抬起无需处理
        break;
    default:
        // 大枚举输入分发：未认领按键有意忽略（a~z 等）
        break;
    }
}

void Game::OnMousePressed(int64_t key)
{
    std::cout << "OnMousePressed" << std::endl;
}

void Game::OnMouseReleased(int64_t key)
{
    std::cout << "OnMouseReleased" << std::endl;
}

void Game::OnEngineFixedUpdate(float delta)
{
    auto player = GetSprite("player");
    if (!player || !player->GetGdSprite())
    {
        return;
    }

    XVec2 force{};

    if (mData->move_up)
    {
        force.y += 1500.0f;
    }
    if (mData->move_down)
    {
        force.y -= 1500.0f;
    }

    if (mData->move_left)
    {
        force.x -= 800.0f;
    }

    if (mData->move_right)
    {
        force.x += 800.0f;
    }

    // SPX 侧的 AddImpulse 会在当前动态物理帧消费并清零。
    // 每个固定帧提交 force * delta，等价于持续施加 force，
    // 同时避免使用当前不会自动清零的 external_forces。
    if (force.x != 0.0f || force.y != 0.0f)
    {
        player->GetGdSprite()->AddImpulse(
            XVec2{force.x * delta, force.y * delta});
    }
}

void Game::OnSpriteCollisionEnter(Object_t src, Object_t dest)
{
    auto src_sprite = GetSprite(src);
    auto dest_sprite = GetSprite(dest);
    if (src_sprite && dest_sprite)
    {
        std::cout << "collisionEnter:" << src_sprite->GetName() << " " << dest_sprite->GetName() << std::endl;
    }
}

void Game::OnSpriteTriggerEnter(Object_t src, Object_t dest)
{
    auto src_sprite = GetSprite(src);
    auto dest_sprite = GetSprite(dest);
    if (src_sprite && dest_sprite)
    {
        std::cout << "triggerEnter:" << src_sprite->GetName() << " " << dest_sprite->GetName() << std::endl;
    }
}

void Game::OnSpriteTriggerExited(Object_t src, Object_t dest)
{
    auto src_sprite = GetSprite(src);
    auto dest_sprite = GetSprite(dest);
    if (src_sprite && dest_sprite)
    {
        std::cout << "triggerExited:" << src_sprite->GetName() << " " << dest_sprite->GetName() << std::endl;
    }
}

void Game::OnSpriteScreenEntered(Object_t sprite_id)
{
    std::cout << "OnSpriteScreenEntered:" << sprite_id << std::endl;
    if (auto s = GetSprite(sprite_id))
    {
        std::cout << "sprite name:" << s->GetName() << std::endl;
    }
}

void Game::OnSpriteScreenExited(Object_t sprite_id)
{
    std::cout << "OnSpriteScreenExited:" << sprite_id << std::endl;
    if (auto s = GetSprite(sprite_id))
    {
        std::cout << "sprite name:" << s->GetName() << std::endl;
    }
}

void Game::OnUiNodeDestoryed(Object_t sprite_id)
{
}

sptr<ISprite> Game::GetSprite(const std::string &name)
{
    for (auto &s : mData->sprites)
    {
        if (s->GetName() == name)
        {
            return s;
        }
    }
    return nullptr;
}

sptr<ISprite> Game::GetSprite(Object_t id)
{
    for (auto &s : mData->sprites)
    {
        if (s->GetGdSprite()->GetID() == id)
        {
            return s;
        }
    }
    return nullptr;
}

std::vector<sptr<ISprite>> Game::GetSprites() const
{
    return mData->sprites;
}

sptr<ICamera> Game::GetCamera() const
{
    return mData->camera;
}

sptr<IUiComponent> Game::GetMonitor() const
{
    return mData->monitor;
}

sptr<IUiComponent> Game::GetUiask() const
{
    return mData->uiask;
}

void Game::updateBubble()
{
    // 更新精灵的quote,临时测试
    auto sprites = GetSprites();
    for (auto s : sprites)
    {
        auto quote = s->GetQuoteBubble();
        auto say = s->GetTextBubble();
        if (!s->GetGdSprite())
            continue;
        // 世界坐标 → 屏幕像素 → 除以 UI 画布缩放得 Control 局部坐标
        auto screen = GetCamera()->WorldToScreen(s->GetGdSprite()->GetPosition());
        if (quote)
        {
            auto ui_node = quote->GetUiComponent()->GetUiNode();
            // 屏幕像素 → 父级坐标系：完整逆变换，节点自身缩放/父链平移均正确
            ui_node->SetPosition(ui_node->ScreenToParent(screen));
        }
        if (say)
        {
            auto ui_node = say->GetUiComponent()->GetUiNode();
            ui_node->SetPosition(ui_node->ScreenToParent(screen));
        }
    }
}

void Game::updatePlayerAnimation()
{
    auto player = GetSprite("player");
    if (!player || !player->GetGdSprite())
    {
        return;
    }

    const int horizontal = static_cast<int>(mData->move_right) -
                           static_cast<int>(mData->move_left);
    const int vertical = static_cast<int>(mData->move_up) -
                         static_cast<int>(mData->move_down);

    PlayerVisualState next_state = PlayerVisualState::Idle;
    if (vertical != 0)
    {
        next_state = PlayerVisualState::Up;
    }
    else if (horizontal != 0)
    {
        next_state = PlayerVisualState::Walk;
    }

    if (next_state == mData->player_visual_state)
    {
        return;
    }

    auto gdplayer = player->GetGdSprite();
    switch (next_state)
    {
    case PlayerVisualState::Idle:
        gdplayer->SetTexture("res://assets/player.png");
        break;
    case PlayerVisualState::Walk:
        gdplayer->PlayAnimation("walk", 1.0f, true, false);
        break;
    case PlayerVisualState::Up:
        gdplayer->PlayAnimation("up", 1.0f, true, false);
        break;
    }

    mData->player_visual_state = next_state;
}

void Game::initPlayer()
{
    sptr<ISprite> player;
    // 设置游戏精灵
    player = makeShareObject<Sprite>("player");
    auto gdplayer = player->GetOrCreateGdSprite(SpriteType::sprite);
    gdplayer->SetPosition(XVec2{0, 0});
    // player->CreateGdSprite("", XVec2{0, 0});

    gdplayer->SetTexture("res://assets/player.png");

    gdplayer->SetZIndex(0);

    gdplayer->SetPhysicsMode(PhysicsMode::Dynamic);
    // 重力
    gdplayer->SetUseGravity(true);
    gdplayer->SetGravity(980.0f);
    gdplayer->SetGravityScale(0.0f);
    // 物理参数
    gdplayer->SetMass(1.0f);
    gdplayer->SetDrag(2.0f);

    // 玩家实体碰撞形状 碰撞过滤
    gdplayer->SetCollisionEnable(true);
    gdplayer->SetColliderCircle(XVec2{0.0f, 0.0f}, 32.0f);
    gdplayer->SetCollisionLayer(1);
    gdplayer->SetCollisionMask(2);

    gdplayer->SetTriggerCircle(XVec2{0.0f, 0.0f}, 60.0f);
    gdplayer->SetTriggerLayer(1);
    gdplayer->SetTriggerMask(2);

    mData->sprites.push_back(player);

    // auto bubble = player->GetOrCreateQuoteBubble();

    // auto say = player->GetOrCreateTextBubble();

    gdplayer->SetTypeName("Player");

    // 相机改为死区跟随，人物不再被钉在屏幕正中。
    mData->camera->SetFollowSprite(player);
    // 引擎自带的位置平滑会和 Follow 的阻尼叠加成两段延迟，
    // 平滑交给 Follow 自己做。
    mData->camera->SetCameraSmoothing(false);
    // 这两个值决定手感，改这里就够了。
    mData->camera->SetFollowDeadzone(XVec2{0.5f, 0.35f});
    mData->camera->SetFollowDamping(6.0f);

    // 音频测试
    {
        auto audio = player->GetOrCreateAudio();
        audio->CreateAudio();
        auto aid = audio->PlayFollowCamera("res://assets/bgm.wav");
        audio->SetLoop(aid, true);
        audio->SetVolume(0.8);
    }

    {
        sptr<ISprite> player;
        // 设置游戏精灵
        player = makeShareObject<Sprite>("player2");
        auto gdplayer = player->GetOrCreateGdSprite(SpriteType::sprite);
        gdplayer->SetPosition(XVec2{100, 0});
        // player->CreateGdSprite("", XVec2{0, 0});

        gdplayer->SetTexture("res://assets/player.png");

        gdplayer->SetZIndex(0);

        gdplayer->SetPhysicsMode(PhysicsMode::NoPhysics);

        mData->sprites.push_back(player);
    }
}

void Game::initAsk()
{
    // uiask节点创建
    mData->uiask = makeShareObject<UiAsk>();
    auto uiask = mData->uiask->asDerived<UiAsk>();
    if (mData->uiask->CreateGdNode("res://engine/ui/UiAsk.tscn"))
    {
        mData->uiask->GetUiNode()->SetVisible(false);
        mData->uiask->BindVariantNodes();
        auto ask_body = uiask->GetChildUiNode(UiAskNodeType::askBody);
        if (ask_body)
        {
            ask_body->SetVisible(true);
        }
        auto label_ask = uiask->GetChildUiNode(UiAskNodeType::askLabel);
        label_ask->SetText("2134429530859045646456456456456666666666346734567375543457457347435734575437337354680456");
    }
}

void Game::initBackGround()
{
    // 设置背景

    auto background = makeShareObject<Sprite>("background");
    auto gbbackground = background->GetOrCreateGdSprite(SpriteType::backdrop);
    //  background->CreateGdBackdrop();

    // 设置纹理
    gbbackground->SetTexture("res://assets/background.png");
    gbbackground->SetZIndex(-1);
    // viewport 960 540
    // 图片2400 1600
    // background->GetGdSprite()->SetPosition(XVec2{480,-360});
    mData->sprites.push_back(background);

    // 设置纹理位置，是的背景和viewport对齐
}

void Game::initEnamy()
{
    auto rock = makeShareObject<Sprite>("rock");
    auto gdrock = rock->GetOrCreateGdSprite(SpriteType::sprite);
    gdrock->SetPosition(XVec2{200, 200});

    gdrock->SetTexture("res://assets/rock_transparent.png");

    gdrock->SetZIndex(0);

    gdrock->SetPosition(XVec2{200, 200});

    gdrock->SetScale(XVec2{0.1f, 0.1f});

    gdrock->SetPhysicsMode(PhysicsMode::Static);
    // 根节点缩放为 0.1，因此 450 的局部半径最终显示为约 45 像素。、
    gdrock->SetColliderCircle(XVec2{0.0f, 0.0f}, 450.0f);
    gdrock->SetCollisionLayer(2);
    gdrock->SetCollisionMask(1);

    gdrock->SetTriggerCircle(XVec2{0.0f, 0.0f}, 450.0f);
    gdrock->SetTriggerLayer(2);
    gdrock->SetTriggerMask(1);

    mData->sprites.push_back(rock);
}

void Game::initResource()
{
    auto mgr = DataManger::getInstance().getResMgr()->asDerived<ResMgr>();
    std::vector<AnimationFrameDesc> frames1{
        {"res://assets/dodge_the_creeps_2d_assets/art/playerGrey_walk1.png", 1, {0, 0}},
        {"res://assets/dodge_the_creeps_2d_assets/art/playerGrey_walk2.png", 1, {0, 0}},
    };

    std::vector<AnimationFrameDesc> frames2{
        {"res://assets/dodge_the_creeps_2d_assets/art/playerGrey_up1.png", 1, {0, 0}},
        {"res://assets/dodge_the_creeps_2d_assets/art/playerGrey_up2.png", 1, {0, 0}},
    };

    mgr->RegisterAnimation("Player", "walk", frames1, 8);
    mgr->RegisterAnimation("Player", "up", frames2, 8);
}

void Game::initMonitor()
{
    if (mData->isMonitorInit == false)
    {
        // 监视器节点 创建
        mData->monitor = makeShareObject<Monitor>();
        mData->monitor->CreateGdNode("res://engine/ui/UiMonitor.tscn");
        mData->monitor->BindVariantNodes();

        mData->monitor->GetUiNode()->SetVisible(true);
        mData->monitor->GetUiNode()->SetScale(XVec2{1.5f, 1.5f});

        auto m = mData->monitor->asDerived<Monitor>();
        auto root = m->GetChildUiNode(MonitorVariant::List, MonitorNodeType::root);
        if (root)
        {
            root->SetVisible(true);
            root->SetPosition(XVec2{12.0f, 12.0f});

            const std::vector<std::string> list_items{
                "Alice    1200",
                "Bob      980",
                "Catherine 860",
                "David    740",
                "Eva      620",
                "Frank    510",
                "Grace    430",
                "Henry    360",
                "Iris     290",
                "Jack     180",
                "Kate     120",
                "Leo       80",
            };
            m->SetListItems("Players sdfcsdf sdf ghdflkjgh l", list_items, XVec4{0.95f, 0.45f, 0.10f, 1.0f});
        }

        mData->isMonitorInit = true;
    }
}
