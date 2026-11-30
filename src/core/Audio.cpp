#include "core/Audio.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

bool Audio::sMuted = false;

namespace
{

constexpr int kSampleRate = 22050;
constexpr float kTwoPi = 6.28318530718f;

std::array<std::vector<int16_t>, static_cast<size_t>(SoundEffect::Count)> gClips;

float hashNoise(int n)
{
    n = (n << 13) ^ n;
    return 1.0f - static_cast<float>((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f;
}

std::vector<int16_t> makeSilencedShot(float duration, float startFreq, float endFreq, float noiseAmt, float gain)
{
    int count = static_cast<int>(duration * kSampleRate);
    std::vector<int16_t> pcm(count);
    float phase = 0.0f;
    float lpNoise = 0.0f;

    for (int i = 0; i < count; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(count);
        float env = std::exp(-t * 10.5f) * std::min(1.0f, t * 80.0f);
        float freq = startFreq + (endFreq - startFreq) * std::pow(t, 0.45f);
        phase += kTwoPi * freq / static_cast<float>(kSampleRate);

        float rawNoise = hashNoise(i * 3 + 17);
        lpNoise = lpNoise * 0.55f + rawNoise * 0.45f;

        float sample = (std::sin(phase) * (1.0f - noiseAmt) + lpNoise * noiseAmt) * env * gain;
        sample = std::clamp(sample, -1.0f, 1.0f);
        pcm[i] = static_cast<int16_t>(sample * 28000.0f);
    }
    return pcm;
}

std::vector<int16_t> makeToneSequence(float duration, float f1, float f2, bool metallic)
{
    int count = static_cast<int>(duration * kSampleRate);
    std::vector<int16_t> pcm(count);
    float p1 = 0.0f;
    float p2 = 0.0f;

    for (int i = 0; i < count; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(count);
        float freq = (t < 0.45f || f2 <= 0.0f) ? f1 : f2;
        float localT = (t < 0.45f || f2 <= 0.0f) ? t : (t - 0.45f);
        float env = std::exp(-localT * (metallic ? 14.0f : 9.0f));

        p1 += kTwoPi * freq / static_cast<float>(kSampleRate);
        p2 += kTwoPi * (freq * (metallic ? 1.503f : 2.0f)) / static_cast<float>(kSampleRate);

        float sample = (std::sin(p1) * 0.7f + std::sin(p2) * 0.3f) * env * 0.55f;
        pcm[i] = static_cast<int16_t>(std::clamp(sample, -1.0f, 1.0f) * 26000.0f);
    }
    return pcm;
}

std::vector<int16_t> makeMechClick(float duration, float f1, float f2, float splitT, float noiseMix, float amp)
{
    int count = static_cast<int>(duration * kSampleRate);
    std::vector<int16_t> pcm(count, 0);
    float phase = 0.0f;

    for (int i = 0; i < count; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(count);
        float freq = (t < splitT) ? f1 : f2;
        float localT = (t < splitT) ? (t / std::max(0.01f, splitT)) : ((t - splitT) / std::max(0.01f, 1.0f - splitT));
        float env = std::exp(-localT * 6.5f);
        phase += kTwoPi * freq / static_cast<float>(kSampleRate);
        float sig = std::sin(phase) * (1.0f - noiseMix) + hashNoise(i * 5 + 31) * noiseMix;
        pcm[i] = static_cast<int16_t>(std::clamp(sig * env * amp, -1.0f, 1.0f) * 26000.0f);
    }
    return pcm;
}

std::vector<int16_t> makeFanfareSound()
{
    // 4-note ascending celebratory fanfare: C5 -> E5 -> G5 -> C6
    const float notes[4] = {523.25f, 659.25f, 783.99f, 1046.50f};
    int count = static_cast<int>(0.44f * kSampleRate);
    std::vector<int16_t> pcm(count, 0);
    float p1 = 0.0f, p2 = 0.0f;

    for (int i = 0; i < count; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(count);
        int step = std::min(3, static_cast<int>(t * 4.0f));
        float localT = (t * 4.0f) - static_cast<float>(step);
        float env = std::exp(-localT * (step == 3 ? 3.5f : 5.5f));
        float freq = notes[step];

        p1 += kTwoPi * freq / static_cast<float>(kSampleRate);
        p2 += kTwoPi * (freq * 2.0f) / static_cast<float>(kSampleRate);

        float sample = (std::sin(p1) * 0.72f + std::sin(p2) * 0.28f) * env * 0.58f;
        pcm[i] = static_cast<int16_t>(std::clamp(sample, -1.0f, 1.0f) * 27000.0f);
    }
    return pcm;
}

std::vector<int16_t> makeTeleportSound()
{
    int count = static_cast<int>(0.28f * kSampleRate);
    std::vector<int16_t> pcm(count);
    float phase = 0.0f;

    for (int i = 0; i < count; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(count);
        float env = std::sin(t * 3.14159265f);
        float freq = 220.0f + 760.0f * (t * t);
        phase += kTwoPi * freq / static_cast<float>(kSampleRate);
        float sample = (std::sin(phase) * 0.7f + std::sin(phase * 1.5f) * 0.3f) * env * 0.55f;
        pcm[i] = static_cast<int16_t>(std::clamp(sample, -1.0f, 1.0f) * 26000.0f);
    }
    return pcm;
}

#ifdef _WIN32
struct VoiceChannel
{
    HWAVEOUT handle = nullptr;
    WAVEHDR header{};
    std::vector<int16_t> buffer;
    bool open = false;
    bool prepared = false;
};

constexpr size_t kNumVoices = 12;
std::array<VoiceChannel, kNumVoices> gVoices;
size_t gNextVoice = 0;
bool gInitialized = false;
#endif

} // namespace

void Audio::init()
{
    gClips[static_cast<size_t>(SoundEffect::PhantomShot)]  = makeSilencedShot(0.085f, 195.0f, 48.0f, 0.52f, 0.72f);
    gClips[static_cast<size_t>(SoundEffect::SpectreShot)]  = makeSilencedShot(0.068f, 250.0f, 68.0f, 0.48f, 0.62f);
    gClips[static_cast<size_t>(SoundEffect::GhostShot)]    = makeSilencedShot(0.075f, 310.0f, 82.0f, 0.42f, 0.68f);
    gClips[static_cast<size_t>(SoundEffect::EnemyShot)]    = makeSilencedShot(0.080f, 340.0f, 95.0f, 0.58f, 0.55f);
    gClips[static_cast<size_t>(SoundEffect::HitMarker)]    = makeToneSequence(0.030f, 980.0f, 0.0f, false);
    gClips[static_cast<size_t>(SoundEffect::HeadshotDink)] = makeToneSequence(0.140f, 1920.0f, 0.0f, true);
    gClips[static_cast<size_t>(SoundEffect::KillChime)]    = makeToneSequence(0.220f, 587.3f, 880.0f, false);
    gClips[static_cast<size_t>(SoundEffect::Reload)]       = makeMechClick(0.095f, 520.0f, 760.0f, 0.5f, 0.45f, 0.65f);
    gClips[static_cast<size_t>(SoundEffect::ReloadMagOut)] = makeMechClick(0.090f, 560.0f, 310.0f, 0.35f, 0.48f, 0.65f);
    gClips[static_cast<size_t>(SoundEffect::ReloadMagIn)]  = makeMechClick(0.105f, 180.0f, 640.0f, 0.45f, 0.42f, 0.78f);
    gClips[static_cast<size_t>(SoundEffect::ReloadBolt)]   = makeMechClick(0.125f, 780.0f, 1080.0f, 0.48f, 0.52f, 0.72f);
    gClips[static_cast<size_t>(SoundEffect::NewRecord)]    = makeFanfareSound();
    gClips[static_cast<size_t>(SoundEffect::Pickup)]       = makeToneSequence(0.180f, 523.2f, 784.0f, false);
    gClips[static_cast<size_t>(SoundEffect::PlayerHurt)]   = makeSilencedShot(0.110f, 125.0f, 38.0f, 0.35f, 0.75f);
    gClips[static_cast<size_t>(SoundEffect::Teleport)]     = makeTeleportSound();
    gClips[static_cast<size_t>(SoundEffect::Footstep)]     = makeSilencedShot(0.042f, 95.0f, 42.0f, 0.65f, 0.28f);

#ifdef _WIN32
    WAVEFORMATEX fmt{};
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 1;
    fmt.nSamplesPerSec = kSampleRate;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 2;
    fmt.nAvgBytesPerSec = kSampleRate * 2;

    for (auto& v : gVoices)
    {
        if (waveOutOpen(&v.handle, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR)
        {
            v.open = true;
            v.buffer.resize(kSampleRate / 2, 0);
        }
    }
    gInitialized = true;
#endif
}

void Audio::shutdown()
{
#ifdef _WIN32
    if (!gInitialized) return;
    for (auto& v : gVoices)
    {
        if (v.open && v.handle)
        {
            waveOutReset(v.handle);
            if (v.prepared)
            {
                waveOutUnprepareHeader(v.handle, &v.header, sizeof(WAVEHDR));
                v.prepared = false;
            }
            waveOutClose(v.handle);
            v.handle = nullptr;
            v.open = false;
        }
    }
    gInitialized = false;
#endif
}

void Audio::play(SoundEffect sfx, float volume)
{
    if (sMuted || volume <= 0.01f) return;

#ifdef _WIN32
    if (!gInitialized) return;

    const auto& clip = gClips[static_cast<size_t>(sfx)];
    if (clip.empty()) return;

    float clampedVol = std::clamp(volume, 0.0f, 1.0f);

    VoiceChannel* chosen = nullptr;
    for (size_t attempt = 0; attempt < kNumVoices; ++attempt)
    {
        size_t idx = (gNextVoice + attempt) % kNumVoices;
        auto& v = gVoices[idx];
        if (!v.open) continue;

        if (!v.prepared || (v.header.dwFlags & WHDR_DONE))
        {
            chosen = &v;
            gNextVoice = (idx + 1) % kNumVoices;
            break;
        }
    }

    if (!chosen) return;

    if (chosen->prepared)
    {
        waveOutUnprepareHeader(chosen->handle, &chosen->header, sizeof(WAVEHDR));
        chosen->prepared = false;
    }

    if (chosen->buffer.size() < clip.size())
    {
        chosen->buffer.resize(clip.size());
    }

    for (size_t i = 0; i < clip.size(); ++i)
    {
        chosen->buffer[i] = static_cast<int16_t>(static_cast<float>(clip[i]) * clampedVol);
    }

    chosen->header = {};
    chosen->header.lpData = reinterpret_cast<LPSTR>(chosen->buffer.data());
    chosen->header.dwBufferLength = static_cast<DWORD>(clip.size() * sizeof(int16_t));

    if (waveOutPrepareHeader(chosen->handle, &chosen->header, sizeof(WAVEHDR)) == MMSYSERR_NOERROR)
    {
        chosen->prepared = true;
        waveOutWrite(chosen->handle, &chosen->header, sizeof(WAVEHDR));
    }
#else
    (void)sfx;
    (void)volume;
#endif
}
