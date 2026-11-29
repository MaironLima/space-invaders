#pragma once
#include "Gfx.h"
#include <vector>
#include "Spritegen.h"
#include "Damageable.h"

struct ShieldBlock
{
    gfx::Vector2f pos;
    int hp;
    bool alive;
};

class Shield : public Damageable
{
public:
    void init(gfx::Vector2f topLeft);
    void draw(gfx::RenderTarget &rt) const;

    bool checkBulletHit(gfx::Vector2f bulletPos, float bulletRadius = 4.f);

    DamageResult takeDamage(int amount, gfx::Vector2f impact) override;
    bool isAlive() const override;
    bool isHitBy(gfx::Vector2f point, float radius) const override;
    gfx::FloatRect getBounds() const override { return m_bounds; }
    const std::vector<ShieldBlock> &getBlocks() const { return m_blocks; }

private:
    ShieldBlock *findBlock(gfx::Vector2f point, float radius);
    const ShieldBlock *findBlock(gfx::Vector2f point, float radius) const;
    DamageResult damageBlock(ShieldBlock &block, int amount);

    std::vector<ShieldBlock> m_blocks;
    gfx::FloatRect m_bounds;
    float m_blockSize;
};

class ShieldManager
{
public:
    void init();
    void markDirty() { m_shieldDirty = true; }
    void draw(gfx::RenderTarget &rt) const;
    bool checkBulletHit(gfx::Vector2f pos, float r = 4.f);
    std::vector<Shield> &getShields() { return m_shields; }
    void reset();

private:
    std::vector<Shield> m_shields;
    mutable gfx::VertexArray m_shieldVerts;
    mutable bool m_shieldDirty = true;
};
