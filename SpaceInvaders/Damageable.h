#pragma once
#include "Gfx.h"

enum class DamageResult
{
    Ignored,
    Damaged,
    Dead
};

class Damageable
{
public:
    virtual ~Damageable() = default;

    virtual DamageResult takeDamage(int amount, gfx::Vector2f impact) = 0;
    virtual bool isAlive() const = 0;
    virtual bool isHitBy(gfx::Vector2f point, float radius) const = 0;
    virtual gfx::FloatRect getBounds() const = 0;
};
