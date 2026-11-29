#pragma once
#include "Gfx.h"
#include "Spritegen.h"
#include "Bullet.h"
#include "Constants.h"
#include "Damageable.h"

struct FormationState
{
    float offsetX = 0.f;
    float stepY = 0.f;
    int wave = 1;
};

class Enemy : public Damageable
{
public:
    Enemy(EnemyType type, gfx::Vector2f base, int hp, int wave);
    ~Enemy() override = default;

    void update(float dt, gfx::Vector2f playerPos, const FormationState &form, BulletManager &bullets);
    void updateExplosion(float dt);
    void shiftBase(float dy) { m_base.y += dy; }

    DamageResult takeDamage(int amount, gfx::Vector2f impact) override;
    bool isAlive() const override { return m_alive; }
    bool isHitBy(gfx::Vector2f point, float radius) const override;
    gfx::FloatRect getBounds() const override;

    virtual int scoreValue() const = 0;
    virtual gfx::Color color() const = 0;
    virtual bool rams(gfx::Vector2f playerPos) const;
    virtual bool isGone() const { return false; }

    EnemyType type() const { return m_type; }
    gfx::Vector2f pos() const { return m_pos; }
    gfx::Vector2f formationBase() const { return m_base; }
    int hp() const { return m_hp; }
    int maxHp() const { return m_maxHp; }
    bool isExploding() const { return m_exploding; }
    int explodeFrame() const { return m_explodeFrame; }

protected:
    virtual void move(float dt, gfx::Vector2f playerPos, const FormationState &form) = 0;
    virtual void attack(BulletManager &bullets) = 0;
    virtual bool canAttack() const { return true; }

    void place(const FormationState &form, gfx::Vector2f extra);
    void fireStraight(BulletManager &bullets);

    gfx::Vector2f m_pos;
    gfx::Vector2f m_base;
    float m_phase = 0.f;
    float m_speedMod = 1.f;

private:
    void shoot(float dt, BulletManager &bullets);
    void kill();

    EnemyType m_type;
    float m_halfW = 16.f;
    float m_halfH = 16.f;
    int m_hp = 1;
    int m_maxHp = 1;
    bool m_alive = true;
    float m_shootTimer = 0.f;
    float m_shootInterval = 2.f;
    float m_hitFlash = 0.f;
    bool m_exploding = false;
    float m_explodeTimer = 0.f;
    int m_explodeFrame = 0;
};

class Drone : public Enemy
{
public:
    Drone(gfx::Vector2f base, int wave) : Enemy(EnemyType::Drone, base, 1, wave) {}

    int scoreValue() const override { return Cfg::SCORE_DRONE; }
    gfx::Color color() const override { return Cfg::COL_DRONE; }

protected:
    void move(float dt, gfx::Vector2f playerPos, const FormationState &form) override;
    void attack(BulletManager &bullets) override;
};

class Invader : public Enemy
{
public:
    Invader(gfx::Vector2f base, int wave) : Enemy(EnemyType::Invader, base, 1, wave) {}

    int scoreValue() const override { return Cfg::SCORE_INVADER; }
    gfx::Color color() const override { return Cfg::COL_INVADER; }

protected:
    void move(float dt, gfx::Vector2f playerPos, const FormationState &form) override;
    void attack(BulletManager &bullets) override;
};

class Brute : public Enemy
{
public:
    Brute(gfx::Vector2f base, int wave) : Enemy(EnemyType::Brute, base, 2, wave) {}

    int scoreValue() const override { return Cfg::SCORE_BRUTE; }
    gfx::Color color() const override { return Cfg::COL_BRUTE; }

protected:
    void move(float dt, gfx::Vector2f playerPos, const FormationState &form) override;
    void attack(BulletManager &bullets) override;
};

class Kamikaze : public Enemy
{
public:
    Kamikaze(gfx::Vector2f base, int wave) : Enemy(EnemyType::Kamikaze, base, 1, wave) {}

    int scoreValue() const override { return Cfg::SCORE_KAMIKAZE; }
    gfx::Color color() const override { return Cfg::COL_KAMIKAZE; }
    bool rams(gfx::Vector2f playerPos) const override;
    bool isDiving() const { return m_diving; }

protected:
    void move(float dt, gfx::Vector2f playerPos, const FormationState &form) override;
    void attack(BulletManager &bullets) override;
    bool canAttack() const override { return !m_diving; }

private:
    float m_diveTimer = 0.f;
    bool m_diving = false;
};

class Elite : public Enemy
{
public:
    Elite(gfx::Vector2f base, int wave) : Enemy(EnemyType::Elite, base, 3, wave) {}

    int scoreValue() const override { return Cfg::SCORE_ELITE; }
    gfx::Color color() const override { return Cfg::COL_ELITE; }

protected:
    void move(float dt, gfx::Vector2f playerPos, const FormationState &form) override;
    void attack(BulletManager &bullets) override;
};

class UFO : public Enemy
{
public:
    UFO(gfx::Vector2f start, int wave)
        : Enemy(EnemyType::UFO, start, 1, wave), m_dir(start.x < 0.f ? 1.f : -1.f) {}

    int scoreValue() const override { return Cfg::UFO_SCORE; }
    gfx::Color color() const override { return Cfg::COL_UFO; }
    bool isHitBy(gfx::Vector2f point, float radius) const override;
    bool isGone() const override;

protected:
    void move(float dt, gfx::Vector2f playerPos, const FormationState &form) override;
    void attack(BulletManager &) override {}
    bool canAttack() const override { return false; }

private:
    float m_dir;
};
