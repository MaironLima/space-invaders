#pragma once
#include "Gfx.h"
#include <vector>

struct Particle
{
    gfx::Vector2f pos, vel;
    gfx::Color color;
    float life, maxLife, size;
};

struct FloatingText
{
    gfx::Vector2f pos, vel;
    std::string text;
    gfx::Color color;
    float life, maxLife;
    unsigned fontSize;
};

class ParticleSystem
{
public:
    void spawnExplosion(gfx::Vector2f pos, gfx::Color col, int count = 38);
    void spawnHit(gfx::Vector2f pos, gfx::Color col);
    void addFloatingScore(gfx::Vector2f pos, int score, gfx::Color col);
    void update(float dt);
    void draw(gfx::RenderTarget &rt, const gfx::Font &font) const;
    void clear();

private:
    mutable gfx::VertexArray m_verts;
    std::vector<Particle> m_particles;
    std::vector<FloatingText> m_texts;
};
