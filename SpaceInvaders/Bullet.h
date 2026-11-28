#pragma once
#include "Gfx.h"
#include <vector>

enum class BulletOwner
{
    Player,
    Enemy
};

class Bullet
{
public:
    gfx::Vector2f pos;
    gfx::Vector2f vel;
    BulletOwner owner;
    bool alive = true;
    gfx::Color color{255, 80, 80, 255};
};

class BulletManager
{
public:
    void spawnPlayer(gfx::Vector2f pos);

    void spawnEnemy(gfx::Vector2f pos, gfx::Color color = {255, 80, 80, 255});
    void spawnTriple(gfx::Vector2f pos);

    void update(float dt);
    void draw(gfx::RenderTarget &rt) const;

    void killAll() { m_bullets.clear(); }
    std::vector<Bullet> &getAll() { return m_bullets; }

private:
    std::vector<Bullet> m_bullets;

    void spawn(gfx::Vector2f pos, gfx::Vector2f vel, BulletOwner owner);

    mutable gfx::VertexArray m_vaPlayer;
    mutable gfx::VertexArray m_vaEnemy;
    mutable gfx::VertexArray m_vaTrail;
};