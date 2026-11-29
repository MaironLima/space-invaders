#include "SoundManager.h"
#include <raylib.h>
#include <array>
#include <algorithm>
#include <iostream>

namespace
{
    constexpr const char *kSoundDir = "assets/sounds/";
}

const char *SoundManager::fileNameFor(SoundId id)
{
    switch (id)
    {
    case SoundId::Shoot:
        return "shoot";
    case SoundId::EnemyShoot:
        return "enemy_shoot";
    case SoundId::Explosion:
        return "explosion";
    case SoundId::ExplosionBig:
        return "explosion_big";
    case SoundId::Hit:
        return "hit";
    case SoundId::ShieldHit:
        return "shield_hit";
    case SoundId::PlayerHit:
        return "player_hit";
    case SoundId::Powerup:
        return "powerup";
    case SoundId::UfoLoop:
        return "ufo_loop";
    case SoundId::WaveStart:
        return "wave_start";
    case SoundId::GameOver:
        return "game_over";
    case SoundId::Win:
        return "win";
    case SoundId::Count:
        break;
    }
    return "";
}

std::string SoundManager::pathFor(SoundId id)
{
    return std::string(kSoundDir) + fileNameFor(id) + ".wav";
}

struct SoundManager::Impl
{
    std::array<::Sound, kSoundCount> buffers{};
    std::array<bool, kSoundCount> loaded{};

    // Cada voz e um "alias" do som carregado: toca o mesmo audio sem copiar os dados.
    std::array<::Sound, kVoicePoolSize> voices{};
    std::array<bool, kVoicePoolSize> voiceUsed{};
    std::array<float, kVoicePoolSize> voiceBaseVol{};

    // O loop do UFO e a musica tocam em streaming (o raylib so repete Music, nao Sound).
    ::Music loop{};
    ::Music music{};
};

SoundManager::SoundManager() : m(std::make_unique<Impl>()) {}

// ponytail: nao libera o audio ao sair; o processo termina logo em seguida
SoundManager::~SoundManager() = default;

static float toGain(float vol, float master)
{
    return std::clamp(vol * master / 10000.f, 0.f, 1.f);
}

void SoundManager::loadAll()
{
    InitAudioDevice();
    for (std::size_t i = 0; i < kSoundCount; ++i)
    {
        const std::string path = pathFor(static_cast<SoundId>(i));
        if (FileExists(path.c_str()))
            m->buffers[i] = LoadSound(path.c_str());
        m->loaded[i] = m->buffers[i].frameCount > 0;
        if (!m->loaded[i])
            std::cerr << "[SoundManager] nao encontrado: " << path << "\n";
    }
}

void SoundManager::play(SoundId id, float vol, float pitch)
{
    const auto idx = static_cast<std::size_t>(id);
    if (idx >= kSoundCount || !m->loaded[idx])
        return;

    ::Sound &v = m->voices[m_nextVoice];
    if (m->voiceUsed[m_nextVoice])
    {
        StopSound(v);
        UnloadSoundAlias(v);
    }
    v = LoadSoundAlias(m->buffers[idx]);
    m->voiceUsed[m_nextVoice] = true;
    m->voiceBaseVol[m_nextVoice] = vol;
    SetSoundVolume(v, toGain(vol, m_masterVol));
    SetSoundPitch(v, pitch);
    PlaySound(v);

    if (++m_nextVoice >= kVoicePoolSize)
        m_nextVoice = 0;
}

void SoundManager::startLoop(SoundId id, float vol)
{
    const auto idx = static_cast<std::size_t>(id);
    if (idx >= kSoundCount || !m->loaded[idx])
        return;

    if (m_loopId == id && IsMusicStreamPlaying(m->loop))
        return;

    stopLoop();
    m->loop = LoadMusicStream(pathFor(id).c_str());
    if (m->loop.frameCount == 0)
        return;
    m->loop.looping = true;
    m_loopBaseVol = vol;
    SetMusicVolume(m->loop, toGain(vol, m_masterVol));
    PlayMusicStream(m->loop);
    m_loopId = id;
}

void SoundManager::stopLoop()
{
    if (m->loop.frameCount > 0)
    {
        StopMusicStream(m->loop);
        UnloadMusicStream(m->loop);
        m->loop = {};
    }
    m_loopId = SoundId::Count;
}

void SoundManager::startMusic(const std::string &file, float vol)
{
    m_musicBaseVol = vol;
    stopMusic();

    m->music = LoadMusicStream(file.c_str());
    if (m->music.frameCount == 0)
    {
        std::cerr << "[Music] nao encontrado: " << file << "\n";
        return;
    }

    m->music.looping = true;
    SetMusicVolume(m->music, toGain(vol, m_masterVol));
    PlayMusicStream(m->music);
}

void SoundManager::stopMusic()
{
    if (m->music.frameCount > 0)
    {
        StopMusicStream(m->music);
        UnloadMusicStream(m->music);
        m->music = {};
    }
}

void SoundManager::update()
{
    if (m->music.frameCount > 0)
        UpdateMusicStream(m->music);
    if (m->loop.frameCount > 0)
        UpdateMusicStream(m->loop);
}

void SoundManager::setMasterVolume(float v)
{
    m_masterVol = std::clamp(v, 0.f, 100.f);

    if (m->music.frameCount > 0)
        SetMusicVolume(m->music, toGain(m_musicBaseVol, m_masterVol));

    if (m->loop.frameCount > 0)
        SetMusicVolume(m->loop, toGain(m_loopBaseVol, m_masterVol));

    for (std::size_t i = 0; i < kVoicePoolSize; ++i)
        if (m->voiceUsed[i] && IsSoundPlaying(m->voices[i]))
            SetSoundVolume(m->voices[i], toGain(m->voiceBaseVol[i], m_masterVol));
}
