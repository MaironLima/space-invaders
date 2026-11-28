#include "Player.h"
#include "Constants.h"
#include "Spritegen.h"
#include "SoundManager.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

void Player::init()
{
    m_pos = {float(Cfg::W) / 2.f, float(Cfg::H) - 70.f};
    m_lives = Cfg::PLAYER_LIVES;
    m_score = 0;
    m_shootTimer = 0.f;
    m_invulTimer = 0.f;
    m_blinkTimer = 0.f;
    m_visible = true;
    m_rapidTimer = m_tripleTimer = m_shieldTimer = 0.f;
    m_shieldActive = false;
    m_rapidActive = false;
    m_tripleActive = false;
}

void Player::update(float dt, BulletManager &bullets, ParticleSystem &fx)
{
    float speed = Cfg::PLAYER_SPEED;
    auto sz = GFX.player.getSize();
    float halfW = sz.x / 2.f;

    if (gfx::Keyboard::isKeyPressed(gfx::Keyboard::Key::Left) ||
        gfx::Keyboard::isKeyPressed(gfx::Keyboard::Key::A))
        m_pos.x = std::max(halfW, m_pos.x - speed * dt);
    if (gfx::Keyboard::isKeyPressed(gfx::Keyboard::Key::Right) ||
        gfx::Keyboard::isKeyPressed(gfx::Keyboard::Key::D))
        m_pos.x = std::min(float(Cfg::W) - halfW, m_pos.x + speed * dt);

    m_shootTimer -= dt;
    float cd = (m_rapidTimer > 0.f) ? Cfg::PLAYER_SHOOT_CD * 0.35f : Cfg::PLAYER_SHOOT_CD;
    if ((gfx::Keyboard::isKeyPressed(gfx::Keyboard::Key::Space) ||
         gfx::Keyboard::isKeyPressed(gfx::Keyboard::Key::Z)) &&
        m_shootTimer <= 0.f)
    {
        m_shootTimer = cd;
        gfx::Vector2f muzzle = {m_pos.x, m_pos.y - sz.y / 2.f};
        if (m_tripleTimer > 0.f)
            bullets.spawnTriple(muzzle);
        else
            bullets.spawnPlayer(muzzle);
        SFX.play(SoundId::Shoot, 70.f, 0.95f + (float(std::rand() % 10) / 100.f));
    }

    if (m_lifeNotifTimer > 0.f)
    {
        m_lifeNotifTimer -= dt;
        m_lifeNotifAge += dt;
    }

    if (m_rapidTimer > 0.f)
        m_rapidTimer -= dt;
    if (m_rapidTimer <= 0.f)
        m_rapidActive = false;
    if (m_tripleTimer > 0.f)
        m_tripleTimer -= dt;
    if (m_tripleTimer <= 0.f)
        m_tripleActive = false;
    if (m_shieldTimer > 0.f)
    {
        m_shieldTimer -= dt;
        if (m_shieldTimer <= 0.f)
            m_shieldActive = false;
    }

    if (m_invulTimer > 0.f)
    {
        m_invulTimer -= dt;
        m_blinkTimer += dt;
        m_visible = (m_blinkTimer >= Cfg::PLAYER_BLINK)
                        ? (m_blinkTimer = 0.f, !m_visible)
                        : m_visible;
    }
    else
    {
        m_visible = true;
    }

    m_thrustPhase += dt * 12.f;
}

DamageResult Player::takeDamage(int amount, gfx::Vector2f)
{
    if (amount <= 0 || m_invulTimer > 0.f || m_shieldActive)
        return DamageResult::Ignored;

    SFX.play(SoundId::PlayerHit, 85.f);

    m_invulTimer = Cfg::PLAYER_INVUL;
    m_blinkTimer = 0.f;

    m_lives = std::max(0, m_lives - amount);

    if (m_lives <= 0)
        return DamageResult::Dead;

    return DamageResult::Damaged;
}

void Player::applyPowerup(PowerupType pu)
{
    SFX.play(SoundId::Powerup, 80.f);
    switch (pu)
    {
    case PowerupType::Rapid:
        m_rapidActive = true;
        m_rapidTimer = Cfg::POWERUP_DURATION;
        break;
    case PowerupType::Triple:
        m_tripleActive = true, m_tripleTimer = Cfg::POWERUP_DURATION;
        break;
    case PowerupType::Shield:
        m_shieldActive = true;
        m_shieldTimer = Cfg::POWERUP_DURATION;
        break;
    default:
        break;
    }
}

gfx::FloatRect Player::getBounds() const
{
    auto sz = GFX.player.getSize();
    return {{m_pos.x - sz.x / 2.f, m_pos.y - sz.y / 2.f}, {float(sz.x), float(sz.y)}};
}

bool Player::isHitBy(gfx::Vector2f point, float radius) const
{
    gfx::FloatRect b = getBounds();
    b.position -= gfx::Vector2f{radius, radius};
    b.size += gfx::Vector2f{radius * 2.f, radius * 2.f};
    return b.contains(point);
}

void Player::draw(gfx::RenderTarget &rt) const
{
    if (!m_visible)
        return;

    float flameH = 8.f + std::sin(m_thrustPhase) * 5.f;
    auto sz = GFX.player.getSize();

    auto drawFlame = [&](float offsetX)
    {
        gfx::RectangleShape flame({4.f, flameH});
        flame.setOrigin({2.f, 0.f});
        flame.setPosition({m_pos.x + offsetX, m_pos.y + sz.y / 2.f - 4.f});
        float t = std::sin(m_thrustPhase * 1.5f) * 0.5f + 0.5f;
        flame.setFillColor({255, static_cast<std::uint8_t>(100 + t * 155), 20, 200});
        rt.draw(flame);
        gfx::RectangleShape core({2.f, flameH * 0.6f});
        core.setOrigin({1.f, 0.f});
        core.setPosition({m_pos.x + offsetX, m_pos.y + sz.y / 2.f - 4.f});
        core.setFillColor({255, 255, 200, 230});
        rt.draw(core);
    };

    drawFlame(-4.f);
    drawFlame(4.f);
    drawFlame(-18.f);
    drawFlame(18.f);

    gfx::Sprite spr(GFX.player);
    spr.setOrigin({sz.x / 2.f, sz.y / 2.f});
    spr.setPosition(m_pos);
    rt.draw(spr);

    if (m_tripleActive)
    {
        float pulse = std::sin(m_thrustPhase * 2.f) * 0.5f + 0.5f;

        gfx::RectangleShape sideGun({4.f, 12.f});
        sideGun.setOrigin({2.f, 6.f});
        sideGun.setFillColor({80,
                              255,
                              220,
                              static_cast<std::uint8_t>(170 + pulse * 80)});

        sideGun.setPosition({m_pos.x - sz.x * 0.35f,
                             m_pos.y - 2.f});
        rt.draw(sideGun);

        sideGun.setPosition({m_pos.x + sz.x * 0.35f,
                             m_pos.y - 2.f});
        rt.draw(sideGun);

        gfx::CircleShape glow(3.f);
        glow.setOrigin({3.f, 3.f});
        glow.setFillColor({120,
                           255,
                           255,
                           static_cast<std::uint8_t>(80 + pulse * 100)});

        glow.setPosition({m_pos.x - sz.x * 0.35f,
                          m_pos.y - sz.y * 0.35f});
        rt.draw(glow);

        glow.setPosition({m_pos.x + sz.x * 0.35f,
                          m_pos.y - sz.y * 0.35f});
        rt.draw(glow);
    }

    if (m_rapidActive)
    {
        float pulse = std::sin(m_thrustPhase * 8.f) * 0.5f + 0.5f;

        gfx::RectangleShape energy({5.f, 8.f});
        energy.setOrigin({2.5f, 8.f});
        energy.setFillColor({255,
                             static_cast<std::uint8_t>(180 + pulse * 70),
                             40,
                             static_cast<std::uint8_t>(180 + pulse * 75)});

        energy.setPosition({m_pos.x - 8.f,
                            m_pos.y - sz.y * 0.45f});
        rt.draw(energy);

        energy.setPosition({m_pos.x + 8.f,
                            m_pos.y - sz.y * 0.45f});
        rt.draw(energy);

        gfx::CircleShape flash(2.f);
        flash.setOrigin({2.f, 2.f});
        flash.setFillColor({255,
                            255,
                            180,
                            static_cast<std::uint8_t>(120 + pulse * 100)});

        flash.setPosition({m_pos.x,
                           m_pos.y - sz.y * 0.55f});

        rt.draw(flash);
    }

    if (m_shieldActive)
    {
        gfx::CircleShape bubble(sz.x * 0.7f);
        bubble.setOrigin({bubble.getRadius(), bubble.getRadius()});
        bubble.setPosition(m_pos);
        float pulse = std::sin(m_thrustPhase * 0.8f) * 0.5f + 0.5f;
        bubble.setFillColor({80, 150, 255, static_cast<std::uint8_t>(30 + pulse * 20)});
        bubble.setOutlineColor({100, 180, 255, static_cast<std::uint8_t>(150 + pulse * 80)});
        bubble.setOutlineThickness(2.f);
        rt.draw(bubble);
    }
}

void Player::addLife()
{
    m_lives++;
    m_lifeNotifTimer = Cfg::LIFE_NOTIF_DURATION;
    m_lifeNotifAge = 0.f;
}

float Player::lifeNotifAlpha() const
{
    constexpr float fadeIn = 0.3f;
    constexpr float fadeOut = 0.5f;
    float t = m_lifeNotifTimer;
    float age = Cfg::LIFE_NOTIF_DURATION - t;

    float alpha = 1.f;
    if (age < fadeIn)
        alpha = age / fadeIn;
    if (t < fadeOut)
        alpha = t / fadeOut;
    return std::clamp(alpha, 0.f, 1.f) * 255.f;
}

gfx::Vector2f Player::lifeNotifPos() const
{
    float age = Cfg::LIFE_NOTIF_DURATION - m_lifeNotifTimer;
    return {m_pos.x, m_pos.y - 30.f - age * Cfg::LIFE_NOTIF_RISE};
}