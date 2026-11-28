#pragma once
#include "Gfx.h"
#include <array>

enum class EnemyType
{
    Drone,
    Invader,
    Brute,
    Kamikaze,
    Elite,
    UFO
};

struct TextureBank
{
    gfx::Texture player;
    gfx::Texture playerThrust;
    gfx::Texture bulletPlayer;
    gfx::Texture bulletEnemy;
    gfx::Texture bulletEnemyBase;
    std::array<gfx::Texture, 6> enemy;
    std::array<gfx::Texture, 4> shield;
    std::array<gfx::Texture, 4> explosion;
    gfx::Texture powerupRapid;
    gfx::Texture powerupTriple;
    gfx::Texture powerupShield;
    gfx::Texture star;
    gfx::Texture volumeIcon;
    gfx::Texture pauseIcon;

    void generate();

private:
    static gfx::Texture makePlayer();
    static gfx::Texture makeBullet(gfx::Color col, float w, float h);
    static gfx::Texture makeEnemy(EnemyType t);
    static gfx::Texture makeShieldTile(int damage);
    static gfx::Texture makeExplosionFrame(int frame);
    static gfx::Texture makePowerup(gfx::Color col, const std::string &label);

    static bool tryLoad(gfx::Texture &tex, const std::string &path);
};

extern TextureBank GFX;