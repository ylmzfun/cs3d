#pragma once

#include <vector>
#include <mutex>
#include <cstdint>

#ifdef __APPLE__
#include <AudioToolbox/AudioQueue.h>
#endif

enum class SoundId {
    Pistol,
    Rifle,
    SMG,
    Shotgun,
    AWP,
    EnemyShot,
    EnemyDeath,
    Reload,
    Empty,
    Hit,
    Headshot,
    Hurt,
    Footstep,
    WeaponSwitch,
    GrenadeThrow,
    Explosion,
    Scope,
    BombBeep,
    Flash,
    Smoke,
    RifleM4,
    Deagle,
    Count
};

class Audio {
public:
    Audio();
    ~Audio();

    bool init();
    void play(SoundId id, float gain = 1.0f);
    void setMasterVolume(float volume);
    float getMasterVolume() const;
    bool isReady() const { return _ready; }
    void stop();

private:
    static const int kFramesPerBuffer = 1024;

    struct Voice {
        SoundId id;
        size_t position;
        float gain;
    };

    void generateSamples();
    void fillBuffer(int16_t* output, int frames);
    static void audioCallback(void* userData, AudioQueueRef queue,
                              AudioQueueBufferRef buffer);

#ifdef __APPLE__
    AudioQueueRef _queue = nullptr;
#endif
    std::vector<std::vector<float>> _samples;
    std::vector<Voice> _voices;
    mutable std::mutex _mutex;
    float _masterVolume = 0.85f;
    bool _ready = false;
    bool _running = false;
};
