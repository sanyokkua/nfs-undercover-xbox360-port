// SPDX-License-Identifier: MIT
// clang++ -std=c++20 frame_steps_test.cpp -o t && ./t
#include "../frame_steps.h"
#include <cstdio>
#include <vector>

static int failures;
static void check(const char *what, int apart, const std::vector<int> &passed, const std::vector<int> &wanted)
{
    FrameSteps f;
    uint64_t now = 100;
    f.next(now, 5000, apart);                       // the first frame: loading
    for (size_t i = 0; i < passed.size(); i++)
    {
        now += passed[i];
        const int got = f.next(now, passed[i] * 1000.0 / 60, apart);
        if (got != wanted[i]) printf("FAIL %s: frame %zu has %d steps, not %d\n", what, i, got, wanted[i]), failures++;
    }
}

int main()
{
    check("30 from the start", 2, {2, 2, 2, 2, 2, 2}, {2, 2, 2, 2, 2, 2});
    check("60 from the start", 1, {1, 1, 1, 1, 1, 1}, {1, 1, 1, 1, 1, 1});
    check("30, uneven", 2, {2, 0, 4, 2, 3, 1, 2}, {2, 2, 2, 2, 2, 2, 2});
    check("a stall costs one frame of 4 steps", 2, {2, 2, 12, 2, 2, 2, 2}, {2, 2, 4, 2, 2, 2, 2});
    check("loading", 2, {2, 60, 2, 2}, {2, 0, 2, 2});
    // 60 to 30 and back while playing: the new count at once
    FrameSteps f;
    f.next(0, 5000, 1), f.next(1, 16, 1), f.next(2, 16, 1);
    if (f.next(4, 33, 2) != 2) puts("FAIL switch to 30"), failures++;
    if (f.next(5, 16, 1) != 1) puts("FAIL switch to 60"), failures++;
    // Slower than asked: 3 vblanks a picture, no time lost over 300 frames.
    FrameSteps slow;
    int sum = 0;
    slow.next(0, 5000, 1);
    for (int i = 1; i <= 300; i++) sum += slow.next(i * 3, 50, 1);
    if (sum < 894 || sum > 906) printf("FAIL slow: %d steps for 900 vblanks\n", sum), failures++;
    puts(failures ? "frame steps: FAILED" : "frame steps test: ok");
    return failures != 0;
}
