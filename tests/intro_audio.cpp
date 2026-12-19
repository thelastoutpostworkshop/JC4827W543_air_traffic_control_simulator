#include "../src/audio/Intro.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>

namespace {
void silent(const cue::Block& block) {
    for (auto f : block) assert(f.left == 0 && f.right == 0);
}
} // namespace

void testIntroAudio() {
    static_assert(cue::Intro::blocks * cue::frames == 27 * cue::sampleRate / 10);
    cue::Intro intro{}, loud{}, muted{};
    cue::Block normal, full, quiet, fade;
    assert(!intro.active());
    intro.render(normal);
    silent(normal);

    intro.start();
    loud.start();
    muted.start();
    int previous = 0, peak = 0;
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
    assert(peak >= 10000 && peak <= 15500);
    assert(previous == 0 && !intro.active() && !loud.active() && !muted.active());
    intro.render(normal);
    silent(normal);

    // Restarting clears the envelopes, noise filter and reverb tail.
    intro.start();
    cue::Intro fresh{};
    fresh.start();
    for (int b = 0; b < 120; ++b) {
        intro.render(normal);
        fresh.render(full);
        for (int i = 0; i < cue::frames; ++i) assert(normal[i].left == full[i].left);
    }
}
