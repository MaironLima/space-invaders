#pragma once
#include <memory>
#include <string>

enum class SoundId
{
    Shoot,
    EnemyShoot,
    Explosion,
    ExplosionBig,
    Hit,
    ShieldHit,
    PlayerHit,
    Powerup,
    UfoLoop,
    WaveStart,
    GameOver,
    Win,

    Count
};

class SoundManager
{
public:
    static SoundManager &instance()
    {
        static SoundManager s;
        return s;
    }

    SoundManager(const SoundManager &) = delete;
    SoundManager &operator=(const SoundManager &) = delete;

    void loadAll();

    void play(SoundId id, float vol = 80.f, float pitch = 1.f);

    void startLoop(SoundId id, float vol = 55.f);

    void stopLoop();

    void startMusic(const std::string &file, float vol = 35.f);
    void stopMusic();

    // Alimenta os sons em streaming (musica e loop do UFO). Chamar uma vez por quadro.
    void update();

    void setMasterVolume(float v);
    float getMasterVolume() const { return m_masterVol; }

private:
    SoundManager();
    ~SoundManager();

    static constexpr std::size_t kSoundCount = static_cast<std::size_t>(SoundId::Count);
    static constexpr std::size_t kVoicePoolSize = 32;

    static const char *fileNameFor(SoundId id);
    static std::string pathFor(SoundId id);

    // Sons do raylib ficam em SoundManager.cpp, para este header nao depender do raylib.
    struct Impl;
    std::unique_ptr<Impl> m;

    std::size_t m_nextVoice = 0;
    float m_loopBaseVol = 55.f;
    float m_musicBaseVol = 35.f;
    float m_masterVol = 80.f;
    SoundId m_loopId = SoundId::Count;
};

#define SFX SoundManager::instance()
