#include "../src/audio/Intro.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iterator>

namespace {
void silent(const cue::Block& block) {
    for (auto f : block) assert(f.left == 0 && f.right == 0);
}

// Project a note's first 140 ms onto a frequency, even if another note is fading.
using Attack = int16_t[14 * cue::frames];
double amplitude(const Attack& attack, double hz) {
    double real = 0, imag = 0;
    for (size_t i = 0; i < std::size(attack); ++i) {
        const double phase = 6.283185307 * hz * i / cue::sampleRate;
        real += attack[i] * std::cos(phase);
        imag += attack[i] * std::sin(phase);
    }
    return 2 * std::hypot(real, imag) / std::size(attack);
}
} // namespace

void testIntroAudio() {
    static_assert(cue::Intro::blocks * cue::frames == 5 * cue::sampleRate);
    cue::Intro intro{}, loud{}, muted{};
    cue::Block normal, full, quiet, fade;
    assert(!intro.active());
    intro.render(normal);
    silent(normal);

    intro.start();
    loud.start();
    muted.start();
    int previous = 0, peak = 0;
    constexpr double pitches[] = {233.08, 349.23, 311.13, 466.16, 440.00, 349.23};
    static_assert(std::size(pitches) == std::size(cue::Intro::onsets));
    Attack attack{};
    size_t note = 0;
    for (int b = 0; b < cue::Intro::blocks; ++b) {
        assert(intro.active() && loud.active() && muted.active());
        // A touch can interrupt at any block, including a note attack.
        auto skipped = loud;
        skipped.stop();
        skipped.render(fade, 5);
        assert(!skipped.active());
        intro.render(normal);
        loud.render(full, 5);
        muted.render(quiet, 0);
        silent(quiet);
        if (note < std::size(pitches) && b >= cue::Intro::onsets[note]) {
            const int start = (b - cue::Intro::onsets[note]) * cue::frames;
            for (int i = 0; i < cue::frames; ++i) attack[start+i] = normal[i].left;
            if (start + cue::frames == int(std::size(attack))) {
                assert(amplitude(attack, pitches[note]) > 800);
                if (note == 0) {
                    assert(amplitude(attack, 116.54) > 800);
                    assert(amplitude(attack, 466.16) > 600);
                    assert(amplitude(attack, 349.23) < 500);
                }
                ++note;
            }
        }
        if (b == 0) assert(full[0].left == 0);
        assert(fade[0].left == full[0].left && fade[cue::frames - 1].left == 0);
        for (int i = 0; i < cue::frames; ++i) {
            assert(normal[i].left == normal[i].right && full[i].left == full[i].right);
            const int value = normal[i].left, high = full[i].left;
            peak = std::max(peak, std::abs(value));
            assert(std::abs(high) < 26000 && std::abs(high - previous) < 4800);
            assert(std::abs(high * 3 - value * 5) < 12);
            previous = high;
            assert(fade[i].left == fade[i].right);
            assert(std::abs(fade[i].left) <= std::abs(high) + 2);
            if (i > 0) assert(std::abs(fade[i].left - fade[i - 1].left) < 4800);
        }
        skipped.render(fade);
        silent(fade);
    }
    assert(note == std::size(pitches) && peak >= 10000 && peak <= 15500);
    assert(previous == 0 && !intro.active() && !loud.active() && !muted.active());
    intro.render(normal);
    silent(normal);

    // Restarting resets the oscillator phases, envelopes and reverb tail.
    intro.start();
    cue::Intro fresh{};
    fresh.start();
    for (int b = 0; b < cue::Intro::blocks; ++b) {
        intro.render(normal);
        fresh.render(full);
        for (int i = 0; i < cue::frames; ++i) assert(normal[i].left == full[i].left);
    }
}
