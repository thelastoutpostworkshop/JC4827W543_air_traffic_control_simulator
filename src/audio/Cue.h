#pragma once

#include <cmath>
#include <cstdint>

// The sample period divides each 10 ms block exactly. Repeating the steady
// blocks gives a longer speaker check without storing a long PCM recording.
namespace cue {
constexpr int sampleRate = 48000;
constexpr int frames = sampleRate / 100;
constexpr int peak = 5600;
constexpr int selectionBlocks = 16;
constexpr int testBlocks = 60;

struct Stereo {
    int16_t left, right;
};
static_assert(sizeof(Stereo) == 4, "I2S needs packed 16-bit stereo");
using Block = Stereo[frames];

class Chime {
public:
    void init() {
        for (int i = 0; i < frames; ++i) {
            const float phase = 6.283185307f * i / frames;
            const float low = peak * sinf(9 * phase);   // 900 Hz
            const float high = peak * sinf(13 * phase); // 1300 Hz
            const float fade = float(i) / (frames - 1);
            attack[i]  = stereo(low * fade);
            first[i]   = stereo(low);
            second[i]  = stereo(high);
            release[i] = stereo(high * (1 - fade));
        }
    }

    const Block& block(int index, int total) const {
        if (index == 0) return attack;
        if (index == total - 1) return release;
        return index < total / 2 ? first : second;
    }

private:
    static Stereo stereo(float amplitude) {
        const int16_t value = static_cast<int16_t>(amplitude);
        return {value, value};
    }
    Block attack, first, second, release;
};
} // namespace cue
