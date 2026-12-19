#include "Intro.h"
#include <iterator>

namespace cue {
namespace {
// Times are in 10 ms blocks. The quieter second string rings slightly
// sharp. The upper partials fade much faster than the body of each key.
struct Note { int onset; float hz, gain; };
constexpr Note keys[] = {
    {6, 440, 6000}, {36, 659.26f, 4800}, {60, 739.99f, 5300}, {110, 880, 5650}
};
struct Partial { float ratio, gain; int attack; float decay; };
constexpr Partial bell[] = {
    {0.499f, .45f, 2, 23},
    {1.000f, .77f, 1, 41}, {1.003f, .31f, 6, 51},
    {2.002f, .42f, 1, 23}, {3.008f, .23f, 1, 12},
    {4.026f, .12f, 1,  7}, {6.740f, .16f, 1,  4}
};

// Let the open fifth swell underneath the keys, then fill in D major.
struct Pad { int onset; float hz, gain; int attack; float decay; };
constexpr Pad harmony[] = {
    {0, 146.83f, 2100, 24, 61}, {0, 220, 1640, 28, 65},
    {3, 294.12f, 1400, 41, 59}, {37, 330.1f, 1120, 28, 39},
    {108, 146.63f, 2900, 7, 55}, {109, 220.30f, 2040, 9, 47},
    {110, 293.66f, 2550, 5, 43}, {111, 370.2f, 1850, 8, 50},
    {114, 587.33f, 1200, 13, 47}, {118, 660.3f, 800, 17, 41}
};

float flyby(int t) {
    const float offset = (t - 104) / 32.0f;
    return 1.0f / (1 + offset * offset);
}

float fade(int t) {
    if (t < 5) return t / 5.0f;
    if (t > Intro::blocks - 50) return (Intro::blocks - t) / 50.0f;
    return 1;
}
} // namespace

void Intro::start() {
    constexpr int count = std::size(keys) * std::size(bell) + std::size(harmony);
    static_assert(sizeof(voices) / sizeof(Voice) == count);
    int index = 0;
    auto add = [&](int onset, float hz, float gain, int attack, float decay) {
        const float pitch = 2 * sinf(3.14159265f * hz / sampleRate);
        voices[index++] = {0, 1, pitch, 0, gain / attack, expf(-1 / decay), onset, attack};
    };
    for (auto note : keys)
        for (auto partial : bell)
            add(note.onset, note.hz * partial.ratio, note.gain * partial.gain,
                partial.attack, partial.decay);
    for (auto pad : harmony) add(pad.onset, pad.hz, pad.gain, pad.attack, pad.decay);
    remaining = blocks;
    stopping = false;
    noise = 1;
    air = body = rumble = 0;
    cursor = 0;
    reflection = 0;
    for (auto& sample : echo) sample = 0;
}

// Three soft reflections at 35, 54 and 77 ms give the keys some room.
// Keep only the reverb at 8 kHz, averaging in and interpolating back out.
void Intro::addSpace() {
    static_assert(sampleRate % 8000 == 0);
    constexpr int stride = sampleRate / 8000;
    for (int i = 0; i < frames; i += stride) {
        const float next = echo[(cursor + delay - 277) % delay] +
                           echo[(cursor + delay - 431) % delay] + echo[cursor];
        const float step = (next - reflection) / stride;
        float sum = 0;
        for (int j = i; j < i + stride; ++j) {
            sum += mono[j];
            mono[j] += .22f * reflection;
            reflection += step;
        }
        echo[cursor] = int16_t(sum / stride + .27f * next);
        reflection = next;
        if (++cursor == delay) cursor = 0;
    }
}

void Intro::render(Block& out, int level) {
    if (!active()) {
        for (auto& frame : out) frame = {0, 0};
        return;
    }
    const int block = blocks - remaining;
    for (auto& sample : mono) sample = 0;
    for (auto& v : voices) {
        const int age = block - v.onset;
        if (age < 0 || (age >= v.attack && v.level < 0.5f)) continue;
        const float target = age < v.attack ? v.level + v.rise : v.level * v.decay;
        const float step = (target - v.level) / frames;
        float x = v.x, y = v.y, gain = v.level;
        // A coupled oscillator keeps its phase across blocks. Only the
        // gains need interpolation, with no trig in the sample loop.
        for (auto& sample : mono) {
            sample += x * gain;
            x += v.pitch * y;
            y -= v.pitch * x;
            gain += step;
        }
        v.x = x;
        v.y = y;
        v.level = target;
    }

    addSpace();
    // The air brightens, then softens as the aircraft passes the tower.
    const float gain = (level < 0 ? 0 : level > 5 ? 5 : level) / 3.0f;
    float wind = flyby(block), volume = gain * fade(block);
    const float windStep = (flyby(block + 1) - wind) / frames;
    const float fadeStep = ((stopping ? 0 : gain * fade(block + 1)) - volume) / frames;
    for (int i = 0; i < frames; ++i) {
        noise = 1664525u * noise + 1013904223u;
        const float white = float(int(noise >> 16) - 32768);
        const float cutoff = .046f + .145f * wind;
        air += cutoff * (white - air);
        body += cutoff * (air - body);
        rumble += .020f * (body - rumble);
        const int16_t pcm = int16_t((mono[i] + .19f * wind * (body - rumble)) * volume);
        out[i] = {pcm, pcm};
        wind += windStep;
        volume += fadeStep;
    }
    remaining = stopping ? 0 : remaining - 1;
    if (!active()) out[frames - 1] = {0, 0};
}
} // namespace cue
