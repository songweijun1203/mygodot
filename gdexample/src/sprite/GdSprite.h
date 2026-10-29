#pragma once

#include "gdbase/IGdSprite.h"

class GdSprite : public IGdSprite
{
public:
    Object_t GetID() const override;
    void SetId(Object_t t) override;
    void CreateSprite(const SpriteType& type) override;
    void SetTexture(const std::string& path) override;
    void SetZIndex(int64_t z) override;
    void SetPosition(const XVec2& pos) override;
    XVec2 GetPosition() const override;
    void SetScale(const XVec2& s) override;
    void SetPhysicsMode(PhysicsMode mode)override;
    
    void SetColliderCircle(const XVec2 &center, float radius)override;
    void SetColliderRect(const XVec2 &center, const XVec2 &size)override;
    void SetColliderCapsule(const XVec2 &center, const XVec2 &size)override;
    void SetCollisionMask(uint32_t mask)override;
    void SetCollisionLayer(uint32_t layer)override;
    void SetCollisionEnable(bool enablwe) override;

    void SetTriggerEnable(bool enablwe) override;
    void SetTriggerCircle(const XVec2 &center, float radius) override;
    void SetTriggerRect(const XVec2 &center, const XVec2 &size) override;
    void SetTriggerCapsule(const XVec2 &center, const XVec2 &size) override;
    void SetTriggerMask(uint32_t mask) override;
    void SetTriggerLayer(uint32_t layer) override;

    // 速度
    void SetVelocity(const XVec2 &velocity)override;
    XVec2 GetVelocity() const override;

    // 重力
    void SetUseGravity(bool enabled) override;
    void SetGravity(float gravity) override;
    void SetGravityScale(float scale) override;

    // 质量和阻力
    void SetMass(float mass) override;
    void SetDrag(float drag) override;

    // 施力
    void AddForce(const XVec2 &force) override;
    void AddImpulse(const XVec2 &impulse) override;

    bool TouchingColor(const XVec4& color,float color_threshold, float alpha_threshold) override;
    bool TouchingSprite(sptr<IGdSprite> other, float alpha_threshold, bool use_pixel_perfect) override;

    //动画
    void SetTypeName(const std::string &type_name) override;
    void PlayAnimation(const std::string &name,float speed = 1.0f,bool loop = true,bool from_end = false)override;
    void PauseAnimation()override;
    void StopAnimation()override;
    bool IsAnimationPlaying() const override;
protected:
    Object_t id;
};
