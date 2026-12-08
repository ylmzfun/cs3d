#include "Audio/Audio.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <iostream>

#ifdef __APPLE__
#include <AudioToolbox/AudioQueue.h>
#include <AudioToolbox/AudioToolbox.h>
#endif

namespace {

constexpr float kSampleRate = 44100.0f;
constexpr float kPi = 3.14159265358979323846f;

float randSigned() {
    return static_cast<float>(rand() % 2001 - 1000) / 1000.0f;
}

void normalize(std::vector<float>& sample, float peak = 0.92f) {
    float maxAbs = 0.0f;
    for (float v : sample) maxAbs = std::max(maxAbs, fabsf(v));
    if (maxAbs < 0.0001f) return;
    float scale = peak / maxAbs;
    for (float& v : sample) v *= scale;
}

std::vector<float> makeGunshot(float duration, float bodyHz,
                               float noiseAmount, float decay, float crackAmount) {
    int n = static_cast<int>(duration * kSampleRate);
    std::vector<float> s(n, 0.0f);

    float lowpass = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = static_cast<float>(i) / kSampleRate;
        float env = expf(-decay * t);

        float noise = randSigned();
        lowpass += (noise - lowpass) * 0.23f;

        float body = sinf(2.0f * kPi * bodyHz * t) * 0.55f +
                     sinf(2.0f * kPi * bodyHz * 0.5f * t) * 0.25f;
        float crack = (t < 0.006f) ? randSigned() * crackAmount : 0.0f;

        float attack = (t < 0.0012f) ? t / 0.0012f : 1.0f;
        s[i] = (lowpass * noiseAmount * 0.85f + body + crack) * env * attack;
    }
    normalize(s);
    return s;
}

void addClick(std::vector<float>& s, float at, float amp, float hz) {
    int offset = static_cast<int>(at * kSampleRate);
    int len = static_cast<int>(0.05f * kSampleRate);
    for (int j = 0; j < len && offset + j < static_cast<int>(s.size()); j++) {
        float t = static_cast<float>(j) / kSampleRate;
        float env = expf(-65.0f * t);
        s[offset + j] += (randSigned() * 0.55f +
                          sinf(2.0f * kPi * hz * t) * 0.5f) * amp * env;
    }
}

std::vector<float> makeReloadSound() {
    std::vector<float> s(static_cast<int>(0.72f * kSampleRate), 0.0f);
    addClick(s, 0.02f, 0.55f, 800.0f);
    addClick(s, 0.24f, 0.40f, 620.0f);
    addClick(s, 0.48f, 0.58f, 1050.0f);
    normalize(s, 0.8f);
    return s;
}

std::vector<float> makeHitSound(float freq, float duration, float decay) {
    int n = static_cast<int>(duration * kSampleRate);
    std::vector<float> s(n, 0.0f);
    for (int i = 0; i < n; i++) {
        float t = static_cast<float>(i) / kSampleRate;
        float env = expf(-decay * t);
        s[i] = (sinf(2.0f * kPi * freq * t) * 0.7f +
                sinf(2.0f * kPi * freq * 1.5f * t) * 0.25f) * env;
    }
    normalize(s, 0.75f);
    return s;
}

std::vector<float> makeFootstep() {
    int n = static_cast<int>(0.13f * kSampleRate);
    std::vector<float> s(n, 0.0f);
    float lowpass = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = static_cast<float>(i) / kSampleRate;
        float env = expf(-45.0f * t);
        float noise = randSigned();
        lowpass += (noise - lowpass) * 0.12f;
        s[i] = (lowpass * 0.55f + sinf(2.0f * kPi * 95.0f * t) * 0.18f) * env;
    }
    normalize(s, 0.55f);
    return s;
}

std::vector<float> makeHurtSound() {
    int n = static_cast<int>(0.24f * kSampleRate);
    std::vector<float> s(n, 0.0f);
    float lowpass = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = static_cast<float>(i) / kSampleRate;
        float env = expf(-12.0f * t);
        float noise = randSigned();
        lowpass += (noise - lowpass) * 0.08f;
        s[i] = (sinf(2.0f * kPi * 72.0f * t) * 0.45f +
                lowpass * 0.40f) * env;
    }
    normalize(s, 0.7f);
    return s;
}

std::vector<float> makeWeaponSwitch() {
    std::vector<float> s(static_cast<int>(0.10f * kSampleRate), 0.0f);
    addClick(s, 0.005f, 0.55f, 900.0f);
    addClick(s, 0.045f, 0.35f, 1200.0f);
    normalize(s, 0.7f);
    return s;
}

std::vector<float> makeScopeClick() {
    std::vector<float> s(static_cast<int>(0.09f * kSampleRate), 0.0f);
    addClick(s, 0.0f, 0.45f, 1400.0f);
    addClick(s, 0.035f, 0.30f, 900.0f);
    normalize(s, 0.62f);
    return s;
}

std::vector<float> makeBombBeep() {
    std::vector<float> s(static_cast<int>(0.16f * kSampleRate), 0.0f);
    for (size_t i = 0; i < s.size(); i++) {
        float t = static_cast<float>(i) / kSampleRate;
        float attack = t < 0.002f ? t / 0.002f : 1.0f;
        float env = expf(-18.0f * t) * attack;
        s[i] = (sinf(2.0f * kPi * 1450.0f * t) * 0.85f +
                sinf(2.0f * kPi * 2900.0f * t) * 0.22f +
                randSigned() * (t < 0.004f ? 0.25f : 0.0f)) * env;
    }
    normalize(s, 0.78f);
    return s;
}

std::vector<float> makeFlashSound() {
    std::vector<float> s(static_cast<int>(0.58f * kSampleRate), 0.0f);
    for (size_t i = 0; i < s.size(); i++) {
        float t = static_cast<float>(i) / kSampleRate;
        float crackEnv = expf(-55.0f * t);
        float ringEnv = expf(-4.6f * t);
        float ring = sinf(2.0f * kPi * 3100.0f * t) * 0.42f +
                     sinf(2.0f * kPi * 4650.0f * t) * 0.20f;
        s[i] = randSigned() * 0.8f * crackEnv +
               (sinf(2.0f * kPi * 110.0f * t) * 0.25f + ring) * ringEnv;
    }
    normalize(s, 0.85f);
    return s;
}

std::vector<float> makeSmokeSound() {
    std::vector<float> s(static_cast<int>(1.15f * kSampleRate), 0.0f);
    float lowpass = 0.0f;
    for (size_t i = 0; i < s.size(); i++) {
        float t = static_cast<float>(i) / kSampleRate;
        float attack = std::min(1.0f, t / 0.06f);
        float env = attack * expf(-2.4f * t);
        float noise = randSigned();
        lowpass += (noise - lowpass) * 0.055f;
        s[i] = (lowpass * 0.72f + sinf(2.0f * kPi * 72.0f * t) * 0.10f) * env;
    }
    normalize(s, 0.68f);
    return s;
}

} // namespace

Audio::Audio() {}

Audio::~Audio() { stop(); }

bool Audio::init() {
    if (_ready) return true;

    generateSamples();

#ifdef __APPLE__
    AudioStreamBasicDescription format{};
    format.mSampleRate = kSampleRate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    format.mFramesPerPacket = 1;
    format.mChannelsPerFrame = 1;
    format.mBitsPerChannel = 16;
    format.mBytesPerFrame = 2;
    format.mBytesPerPacket = 2;

    OSStatus status = AudioQueueNewOutput(&format, audioCallback, this,
                                          nullptr, nullptr, 0, &_queue);
    if (status != noErr || !_queue) {
        std::cerr << "[AUDIO] AudioQueueNewOutput failed: " << status << std::endl;
        _ready = false;
        _running = false;
        return false;
    }

    _running = true;
    for (int i = 0; i < 4; i++) {
        AudioQueueBufferRef buffer = nullptr;
        status = AudioQueueAllocateBuffer(_queue,
                                          kFramesPerBuffer * sizeof(int16_t),
                                          &buffer);
        if (status != noErr || !buffer) {
            std::cerr << "[AUDIO] allocate failed: " << status << std::endl;
            _running = false;
            AudioQueueDispose(_queue, true);
            _queue = nullptr;
            return false;
        }

        std::vector<int16_t> silence(kFramesPerBuffer, 0);
        memcpy(buffer->mAudioData, silence.data(), kFramesPerBuffer * sizeof(int16_t));
        buffer->mAudioDataByteSize = kFramesPerBuffer * sizeof(int16_t);
        AudioQueueEnqueueBuffer(_queue, buffer, 0, nullptr);
    }

    status = AudioQueueStart(_queue, nullptr);
    if (status != noErr) {
        std::cerr << "[AUDIO] AudioQueueStart failed: " << status << std::endl;
        _running = false;
        AudioQueueDispose(_queue, true);
        _queue = nullptr;
        return false;
    }

    _ready = true;
    return true;
#else
    return false;
#endif
}

void Audio::stop() {
#ifdef __APPLE__
    if (_queue) {
        _running = false;
        AudioQueueStop(_queue, true);
        AudioQueueDispose(_queue, true);
        _queue = nullptr;
    }
#endif
    _ready = false;
    _voices.clear();
}

void Audio::play(SoundId id, float gain) {
    if (!_ready) return;
    int index = static_cast<int>(id);
    if (index < 0 || index >= static_cast<int>(_samples.size())) return;

    std::lock_guard<std::mutex> lock(_mutex);
    if (_voices.size() >= 24) _voices.erase(_voices.begin());
    _voices.push_back(Voice{id, 0, std::clamp(gain, 0.0f, 2.0f)});
}

void Audio::setMasterVolume(float volume) {
    std::lock_guard<std::mutex> lock(_mutex);
    _masterVolume = std::clamp(volume, 0.0f, 1.0f);
}

float Audio::getMasterVolume() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _masterVolume;
}

void Audio::fillBuffer(int16_t* output, int frames) {
    std::vector<float> mix(static_cast<size_t>(frames), 0.0f);

    std::lock_guard<std::mutex> lock(_mutex);
    for (size_t vi = 0; vi < _voices.size();) {
        Voice& voice = _voices[vi];
        const auto& sample = _samples[static_cast<size_t>(voice.id)];
        for (int i = 0; i < frames && voice.position < sample.size(); i++) {
            mix[i] += sample[voice.position++] * voice.gain;
        }
        if (voice.position >= sample.size()) {
            _voices.erase(_voices.begin() + vi);
        } else {
            vi++;
        }
    }

    for (int i = 0; i < frames; i++) {
        float value = mix[i] * _masterVolume;
        if (value > 1.0f) value = 1.0f;
        if (value < -1.0f) value = -1.0f;
        output[i] = static_cast<int16_t>(value * 32767.0f);
    }
}

void Audio::audioCallback(void* userData, AudioQueueRef queue,
                          AudioQueueBufferRef buffer) {
    auto* self = static_cast<Audio*>(userData);
    int frames = kFramesPerBuffer;
    self->fillBuffer(static_cast<int16_t*>(buffer->mAudioData), frames);
    buffer->mAudioDataByteSize = frames * sizeof(int16_t);

    if (self->_running) {
        AudioQueueEnqueueBuffer(queue, buffer, 0, nullptr);
    }
}

void Audio::generateSamples() {
    int count = static_cast<int>(SoundId::Count);
    _samples.clear();
    _samples.resize(count);

    _samples[static_cast<int>(SoundId::Pistol)] =
        makeGunshot(0.16f, 210.0f, 0.55f, 30.0f, 0.9f);
    _samples[static_cast<int>(SoundId::Rifle)] =
        makeGunshot(0.23f, 120.0f, 0.70f, 22.0f, 1.1f);
    _samples[static_cast<int>(SoundId::SMG)] =
        makeGunshot(0.15f, 175.0f, 0.48f, 34.0f, 0.65f);
    _samples[static_cast<int>(SoundId::Shotgun)] =
        makeGunshot(0.32f, 72.0f, 0.85f, 15.0f, 1.2f);
    _samples[static_cast<int>(SoundId::AWP)] =
        makeGunshot(0.42f, 58.0f, 0.78f, 11.0f, 1.35f);
    _samples[static_cast<int>(SoundId::RifleM4)] =
        makeGunshot(0.21f, 152.0f, 0.62f, 20.0f, 0.95f);
    _samples[static_cast<int>(SoundId::Deagle)] =
        makeGunshot(0.30f, 96.0f, 0.86f, 14.0f, 1.30f);
    _samples[static_cast<int>(SoundId::EnemyShot)] =
        makeGunshot(0.20f, 135.0f, 0.50f, 24.0f, 0.75f);

    _samples[static_cast<int>(SoundId::Reload)] = makeReloadSound();
    _samples[static_cast<int>(SoundId::Empty)] = makeHitSound(480.0f, 0.045f, 90.0f);
    _samples[static_cast<int>(SoundId::Hit)] = makeHitSound(1350.0f, 0.065f, 55.0f);
    _samples[static_cast<int>(SoundId::Headshot)] = makeHitSound(2050.0f, 0.085f, 42.0f);
    _samples[static_cast<int>(SoundId::Hurt)] = makeHurtSound();
    _samples[static_cast<int>(SoundId::Footstep)] = makeFootstep();
    _samples[static_cast<int>(SoundId::WeaponSwitch)] = makeWeaponSwitch();
    _samples[static_cast<int>(SoundId::Scope)] = makeScopeClick();
    _samples[static_cast<int>(SoundId::BombBeep)] = makeBombBeep();
    _samples[static_cast<int>(SoundId::Flash)] = makeFlashSound();
    _samples[static_cast<int>(SoundId::Smoke)] = makeSmokeSound();
    _samples[static_cast<int>(SoundId::GrenadeThrow)] =
        makeGunshot(0.12f, 260.0f, 0.20f, 28.0f, 0.25f);
    _samples[static_cast<int>(SoundId::Explosion)] =
        makeGunshot(0.62f, 42.0f, 1.0f, 6.5f, 1.8f);

    // Enemy death: low, dull body thud.
    int deathN = static_cast<int>(0.30f * kSampleRate);
    std::vector<float> death(deathN, 0.0f);
    float lp = 0.0f;
    for (int i = 0; i < deathN; i++) {
        float t = static_cast<float>(i) / kSampleRate;
        float env = expf(-14.0f * t);
        float n = randSigned();
        lp += (n - lp) * 0.06f;
        death[i] = (sinf(2.0f * kPi * 65.0f * t) * 0.45f + lp * 0.35f) * env;
    }
    normalize(death, 0.7f);
    _samples[static_cast<int>(SoundId::EnemyDeath)] = death;
}
