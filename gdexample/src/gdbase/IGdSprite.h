#pragma once

#include "base/DataObject.h"
enum class SpriteType:uint8_t{
    sprite,
    backdrop
};
class IGdSprite : public XBaseObject
{
public:
    virtual ~IGdSprite() = default;
    virtual Object_t GetID() const = 0;
    virtual void SetId(Object_t) = 0;
    virtual void CreateSprite(const SpriteType& type)=0;
    virtual void SetTexture(const std::string &path) = 0;
    virtual void SetZIndex(int64_t z) = 0;
    virtual void SetPosition(const XVec2 &pos) = 0;

    /// @brief 获取精灵的世界坐标系，这个是spx侧的坐标系，x轴向右 Y向上，与godot的Y坐标系相反
    /// @return 
    virtual XVec2 GetPosition() const = 0;
    virtual void SetScale(const XVec2 &pos) = 0;

    // 物理模式
    virtual void SetPhysicsMode(PhysicsMode mode) = 0;

    // 碰撞
    virtual void SetColliderCircle(const XVec2 &center, float radius) = 0;
    virtual void SetColliderRect(const XVec2 &center, const XVec2 &size) = 0;
    virtual void SetColliderCapsule(const XVec2 &center, const XVec2 &size) = 0;
    virtual void SetCollisionMask(uint32_t mask) = 0;
    virtual void SetCollisionLayer(uint32_t layer) = 0;
    virtual void SetCollisionEnable(bool enablwe) =0;

    virtual void SetTriggerEnable(bool enablwe) =0;
    virtual void SetTriggerCircle(const XVec2 &center, float radius) = 0;
    virtual void SetTriggerRect(const XVec2 &center, const XVec2 &size) = 0;
    virtual void SetTriggerCapsule(const XVec2 &center, const XVec2 &size) = 0;
    virtual void SetTriggerMask(uint32_t mask) = 0;
    virtual void SetTriggerLayer(uint32_t layer) = 0;

    // 速度
    virtual void SetVelocity(const XVec2 &velocity) = 0;
    virtual XVec2 GetVelocity() const = 0;

    // 重力
    virtual void SetUseGravity(bool enabled) = 0;
    virtual void SetGravity(float gravity) = 0;
    virtual void SetGravityScale(float scale) = 0;

    // 质量和阻力
    virtual void SetMass(float mass) = 0;
    virtual void SetDrag(float drag) = 0;

    // 施力
    virtual void AddForce(const XVec2 &force) = 0;
    virtual void AddImpulse(const XVec2 &impulse) = 0;

  
    virtual bool TouchingColor(const XVec4& color,float color_threshold, float alpha_threshold) =0;
    virtual bool TouchingSprite(sptr<IGdSprite> other,float alpha_threshold, bool use_pixel_perfect) =0;

    //动画
    virtual void SetTypeName(const std::string &type_name) =0;
    virtual void PlayAnimation(const std::string &name,float speed = 1.0f,bool loop = true,bool from_end = false)=0;
    virtual void PauseAnimation()=0;
    virtual void StopAnimation()=0;
    virtual bool IsAnimationPlaying() const=0;
};
