#include "audio.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <thread>

#ifdef __linux__
#include <pulse/simple.h>
#include <pulse/error.h>
#endif

namespace {

const int SAMPLE_RATE = 22050;
const int MAX_VOICES = 24;

struct Voice {
    Sfx sfx;
    float t;
    float dur;
    float volume;
    float phase;
    float noise;
    uint32_t noiseState;
    bool active;
};

std::mutex g_mutex;
Voice g_voices[MAX_VOICES];
std::atomic<bool> g_running{false};
std::thread g_thread;
bool g_started = false;
double g_lastPlayTime[(int)Sfx::Count] = {};

inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float sine_wave(float phase) {
    return std::sin(phase * 6.2831853f);
}

inline float square_wave(float phase) {
    float p = phase - std::floor(phase);
    return p < 0.5f ? 1.0f : -1.0f;
}

inline float saw_wave(float phase) {
    float p = phase - std::floor(phase);
    return 2.0f * p - 1.0f;
}

float voice_duration(Sfx sfx) {
    switch (sfx) {
        case Sfx::Jump: return 0.14f;
        case Sfx::WallKick: return 0.13f;
        case Sfx::Shoot: return 0.09f;
        case Sfx::EnemyHit: return 0.07f;
        case Sfx::Printer: return 0.32f;
        case Sfx::BossHit: return 0.18f;
        case Sfx::Pickup: return 0.24f;
        case Sfx::Explosion: return 0.36f;
        default: return 0.1f;
    }
}

#ifdef __linux__
float voice_sample(Voice& v) {
    float u = v.t / v.dur;
    float freq = 440.0f;
    float amp = 1.0f - u;
    float sample = 0.0f;

    switch (v.sfx) {
        case Sfx::Jump:
            freq = 280.0f + 540.0f * u;
            v.phase += freq / SAMPLE_RATE;
            sample = square_wave(v.phase) * 0.55f + sine_wave(v.phase) * 0.45f;
            sample *= amp * amp;
            break;
        case Sfx::WallKick:
            freq = 760.0f - 500.0f * u;
            v.phase += freq / SAMPLE_RATE;
            sample = (saw_wave(v.phase) * 0.5f + v.noise * 0.5f) * amp;
            break;
        case Sfx::Shoot:
            freq = 460.0f - 320.0f * u;
            v.phase += freq / SAMPLE_RATE;
            sample = (square_wave(v.phase) * 0.55f + v.noise * 0.35f) * amp * amp;
            break;
        case Sfx::EnemyHit:
            freq = 640.0f - 400.0f * u;
            v.phase += freq / SAMPLE_RATE;
            sample = (square_wave(v.phase) * 0.6f + v.noise * 0.25f) * amp;
            break;
        case Sfx::Printer: {
            freq = 115.0f;
            v.phase += freq / SAMPLE_RATE;
            float gate = std::fmod(v.t, 0.045f) < 0.03f ? 1.0f : 0.0f;
            sample = (square_wave(v.phase) * 0.55f + v.noise * 0.45f) * gate * (0.4f + 0.6f * amp);
            break;
        }
        case Sfx::BossHit:
            freq = 175.0f - 130.0f * u;
            v.phase += freq / SAMPLE_RATE;
            sample = (sine_wave(v.phase) * 0.8f + v.noise * 0.35f) * amp;
            break;
        case Sfx::Pickup: {
            float notes[3] = { 523.25f, 659.25f, 880.0f };
            int note = (int)(u * 3.0f);
            if (note > 2) note = 2;
            freq = notes[note];
            v.phase += freq / SAMPLE_RATE;
            sample = (sine_wave(v.phase) * 0.75f + square_wave(v.phase) * 0.2f) * (1.0f - 0.4f * u);
            break;
        }
        case Sfx::Explosion: {
            // Low rumbling noise burst with a falling thump underneath.
            float low = 0.0f;
            v.noiseState = v.noiseState * 1664525u + 1013904223u;
            float raw = (float)((v.noiseState >> 8) & 0xFFFF) / 32768.0f - 1.0f;
            v.noise = v.noise * 0.82f + raw * 0.18f;
            low = v.noise;
            freq = 95.0f - 55.0f * u;
            v.phase += freq / SAMPLE_RATE;
            sample = (low * 0.85f + sine_wave(v.phase) * 0.6f) * amp;
            break;
        }
        default:
            break;
    }
    return sample;
}
#endif

#ifdef __linux__
void audio_thread_main() {
    pa_sample_spec ss;
    ss.format = PA_SAMPLE_S16LE;
    ss.rate = SAMPLE_RATE;
    ss.channels = 1;

    pa_buffer_attr attr;
    attr.maxlength = (uint32_t)-1;
    attr.tlength = 2048;
    attr.prebuf = 1024;
    attr.minreq = 512;
    attr.fragsize = (uint32_t)-1;

    int err = 0;
    pa_simple* conn = pa_simple_new(nullptr, "Printfall", PA_STREAM_PLAYBACK, nullptr,
                                    "sfx", &ss, nullptr, &attr, &err);
    if (!conn) {
        g_running = false;
        return;
    }

    const int chunk = 256;
    int16_t buffer[chunk];
    double ambTime = 0.0;
    const float notes[8] = { 110.0f, 130.81f, 164.81f, 146.83f, 110.0f, 164.81f, 196.0f, 146.83f };

    while (g_running.load()) {
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            for (int i = 0; i < chunk; i++) {
                float mix = 0.0f;

                // Quiet background drone and slow bass arpeggio.
                float drone = sine_wave((float)(ambTime * 55.0)) * 0.030f +
                              sine_wave((float)(ambTime * 82.5)) * 0.018f;
                drone *= 0.75f + 0.25f * sine_wave((float)(ambTime * 0.13));
                float step = (float)std::fmod(ambTime, 3.6);
                int noteIndex = (int)(step / 0.45f);
                if (noteIndex > 7) noteIndex = 7;
                float noteT = step - (float)noteIndex * 0.45f;
                float noteEnv = std::exp(-noteT * 3.5f);
                float arp = sine_wave((float)(ambTime * notes[noteIndex])) * noteEnv * 0.032f;
                mix += drone + arp;

                for (int v = 0; v < MAX_VOICES; v++) {
                    Voice& voice = g_voices[v];
                    if (!voice.active) continue;
                    voice.noiseState = voice.noiseState * 1664525u + 1013904223u;
                    float raw = (float)((voice.noiseState >> 8) & 0xFFFF) / 32768.0f - 1.0f;
                    voice.noise = voice.noise * 0.7f + raw * 0.3f;
                    mix += voice_sample(voice) * voice.volume * 0.42f;
                    voice.t += 1.0f / SAMPLE_RATE;
                    if (voice.t >= voice.dur) voice.active = false;
                }

                mix = clampf(mix, -1.0f, 1.0f);
                buffer[i] = (int16_t)(mix * 32000.0f);
                ambTime += 1.0 / SAMPLE_RATE;
            }
        }

        if (pa_simple_write(conn, buffer, sizeof(buffer), &err) < 0) {
            break;
        }
    }

    pa_simple_free(conn);
    g_running = false;
}
#else
void audio_thread_main() {
    g_running = false;
}
#endif

} // namespace

void audio_init() {
    if (g_started) return;
    g_started = true;
    std::memset(g_voices, 0, sizeof(g_voices));
    for (int i = 0; i < MAX_VOICES; i++) {
        g_voices[i].active = false;
        g_voices[i].noiseState = (uint32_t)(i * 7919 + 12345);
    }
    g_running.store(true);
    g_thread = std::thread(audio_thread_main);
}

void audio_shutdown() {
    if (!g_started) return;
    g_running.store(false);
    if (g_thread.joinable()) g_thread.join();
    g_started = false;
}

void audio_play(Sfx sfx, float volume) {
    if (!g_started || !g_running.load()) return;
    double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    int idx = (int)sfx;
    if (idx < 0 || idx >= (int)Sfx::Count) return;
    if (now - g_lastPlayTime[idx] < 0.035) return;
    g_lastPlayTime[idx] = now;

    std::lock_guard<std::mutex> lock(g_mutex);
    for (int i = 0; i < MAX_VOICES; i++) {
        if (g_voices[i].active) continue;
        Voice& v = g_voices[i];
        v.sfx = sfx;
        v.t = 0.0f;
        v.dur = voice_duration(sfx);
        v.volume = clampf(volume, 0.0f, 2.0f);
        v.phase = 0.0f;
        v.noise = 0.0f;
        v.active = true;
        return;
    }
}
