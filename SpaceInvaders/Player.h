#pragma once
#include "Gfx.h"
#include "Bullet.h"
#include "Particle.h"
#include "Constants.h"
#include "Powerup.h"
#include "Damageable.h"

class Player : public Damageable
{
public:
    void init();
    void update(float dt, BulletManager &bullets, ParticleSystem &fx);
    void draw(gfx::RenderTarget &rt) const;

    DamageResult takeDamage(int amount, gfx::Vector2f impact) override;
    void applyPowerup(PowerupType pu);

    gfx::FloatRect getBounds() const override;
    bool isHitBy(gfx::Vector2f point, float radius) const override;
    gfx::Vector2f getPos() const { return m_pos; }
    int getLives() const { return m_lives; }
    int getScore() const { return m_score; }
    void addScore(int s) { m_score += s; }
    bool isInvul() const { return m_invulTimer > 0.f; }
    bool isAlive() const override { return m_lives > 0; }

    float getRapidTimer() const { return m_rapidTimer; }
    float getTripleTimer() const { return m_tripleTimer; }
    float getShieldTimer() const { return m_shieldTimer; }
    bool hasShield() const { return m_shieldActive; }

    void addLife();

    bool hasLifeNotif() const { return m_lifeNotifTimer > 0.f; }
    float lifeNotifAlpha() const;
    gfx::Vector2f lifeNotifPos() const;

private:
    gfx::Vector2f m_pos;
    int m_lives = Cfg::PLAYER_LIVES;
    int m_score = 0;
    float m_shootTimer = 0.f;
    float m_invulTimer = 0.f;
    float m_blinkTimer = 0.f;
    bool m_visible = true;

    float m_rapidTimer = 0.f;
    float m_tripleTimer = 0.f;
    float m_shieldTimer = 0.f;

    bool m_shieldActive = false;
    bool m_tripleActive = false;
    bool m_rapidActive = false;

    float m_thrustPhase = 0.f;

    float m_lifeNotifTimer = 0.f;
    float m_lifeNotifAge = 0.f;
};