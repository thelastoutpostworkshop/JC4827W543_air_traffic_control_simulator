#include "Intro.h"
#include <algorithm>
#include <iterator>
#include <type_traits>

namespace cue {
namespace {
struct Note { float hz, gain; int release; };
constexpr Note notes[] = {
    // The opening B flat pairs a 116 Hz sub-octave with 233 and 466 Hz
    // so the low note carries on the board's small speaker.
    {233.08f, 3650, 123},
    {349.23f, 4830, 204},
    {311.13f, 3400, 239},
    {466.16f, 6310, 348},
    {440.00f, 3390, 375},
    {349.23f, 5870, 441},
};

// Ratios are relative to each note. The struck partials die away first.
// A zero decay lets the softer, slightly detuned body swell until release.
struct Partial { float ratio, gain; int attack, decay; };
constexpr Partial tone[] = {
    {0.4996f, .43f,  3, 78}, {0.5010f, .30f,  8, 95},
    {1.0000f, .59f,  1, 36}, {1.0030f, .28f,  5, 40},
    {2.0005f, .39f,  1, 28}, {2.0038f, .23f,  9, 42},
    {3.0070f, .17f,  1, 17}, {4.0050f, .20f,  2, 23},
    {5.0120f, .13f,  1, 11}, {6.7310f, .08f,  1,  8},
    {0.5019f, .17f, 36,  0}, {0.9966f, .19f, 70,  0},
    {1.0000f, .58f, 19,  0}, {1.0077f, .14f, 52,  0},
    {1.9920f, .14f, 31,  0}, {2.0042f, .19f, 24,  0},
    {3.0030f, .16f, 30,  0}, {4.0070f, .13f, 30,  0},
    {0.2504f, .32f, 26, 78}, {0.4977f, .21f, 21,  0},
    {1.4998f, .21f, 17, 47}, {1.5032f, .13f, 38,  0},
    {2.5000f, .08f, 28, 27}, {3.9850f, .075f, 62, 0}
};

float smooth(float t) {
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
} // namespace

void Intro::start() {
    static_assert(std::size(notes) == std::size(onsets));
    static_assert(std::extent_v<decltype(voices), 0> == std::size(notes));
    static_assert(std::extent_v<decltype(voices), 1> == std::size(tone));
    for (auto& note : voices)
        for (auto& v : note) v = {0, 1, 0};
    remaining = blocks;
    stopping = false;
    cursor = 0;
    reflection = 0;
    for (auto& sample : echo) sample = 0;
}

// Diffuse the tail with four reflections. Keep the delay line at 8 kHz
// and interpolate the return so the direct sound stays at 48 kHz.
void Intro::addSpace() {
    constexpr int stride = sampleRate / 8000;
    static_assert(sampleRate % 8000 == 0 && frames % stride == 0);
    for (int i = 0; i < frames; i += stride) {
        const float next = echo[(cursor + delay - 359) % delay] +
                           echo[(cursor + delay - 661) % delay] -
                           echo[(cursor + delay - 971) % delay] + echo[cursor];
        const float step = (next - reflection) / stride;
        float sum = 0;
        for (int j = i; j < i + stride; ++j) {
            sum += mono[j];
            mono[j] += .24f * reflection;
            reflection += step;
        }
        echo[cursor] = int16_t(std::clamp(sum / stride + .231f * next, -32767.f, 32767.f));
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
    for (size_t n = 0; n < std::size(notes); ++n) {
        const Note& note = notes[n];
        const int age = block + 1 - onsets[n];
        const int tail = block + 1 - note.release;
        if (age <= 0 || tail > 32) continue;
        const float release = 1 - smooth(tail / 32.f);
        const float swell = .76f + .24f * smooth(float(age) / (note.release - onsets[n]));
        const float vibrato = .0036f * smooth(age / 26.f) * sinf(.31f * age);
        for (size_t p = 0; p < std::size(tone); ++p) {
            const Partial& partial = tone[p];
            auto& v = voices[n][p];
            const float attack = smooth(float(age) / (partial.attack + 7));
            const float envelope = partial.decay ?
                expf(-float(std::max(0, age - partial.attack)) / partial.decay) : swell;
            const float target = note.gain * partial.gain * attack * envelope * release;
            if (target < .1f && v.level < .1f) continue;
            // Let only the sustained partials drift gently after the strike.
            float hz = note.hz * partial.ratio;
            if (!partial.decay)
                hz *= 1 + vibrato + .0018f * sinf(age * .046f + p * 3.7f);
            const float pitch = 2 * sinf(3.14159265f * hz / sampleRate);
            // Hold phase across blocks and interpolate gain between control points.
            float x = v.x, y = v.y, gain = v.level;
            const float step = (target - gain) / frames;
            for (auto& sample : mono) {
                sample += x * gain;
                x += pitch * y;
                y -= pitch * x;
                gain += step;
            }
            v = {x, y, target};
        }
    }
    addSpace();
    const float gain = std::clamp(level, 0, 5) / 3.f;
    float volume = gain * smooth(remaining / 54.f);
    const float end = stopping ? 0.f : gain * smooth((remaining-1) / 54.f);
    const float step = (end - volume) / frames;
    for (int i = 0; i < frames; ++i) {
        const int16_t pcm = int16_t(std::clamp(mono[i] * volume, -32767.f, 32767.f));
        out[i] = {pcm, pcm};
        volume += step;
    }
    remaining = stopping ? 0 : remaining - 1;
    if (!active()) out[frames-1] = {0, 0};
}
} // namespace cue
