// SPDX-License-Identifier: MIT
// Turns the time the game measured for a frame into whole world steps of 1/60 s, tied to the vblanks that really passed.
// The main loop runs a few frames ahead of the screen: single frames see 0 or 2 vblanks although each picture stands for the
// same time. So a frame gets the usual number of steps, and the difference to the vblanks is made up slowly.
#pragma once
#include <atomic>
#include <cstdint>

extern std::atomic<int> undercover_frame_vblanks;       // the vblanks (1/60 s) between two pictures
extern std::atomic<bool> undercover_vignette_on, undercover_depth_of_field_on;

class FrameSteps
{
public:
    // `vblanks`: counted since the start. Returns 1..4 steps (the game itself never takes more in one frame), or 0: keep the measured time.
    // `apart`: the vblanks between two pictures that the player chose.
    int next(uint64_t vblanks, double measured_ms, int apart)
    {
        if (!started || apart != chosen) usual = chosen = apart, given = started ? last : vblanks;
        if (!started) { started = true; last = vblanks; return 0; }
        const int passed = (int)(vblanks - last);
        last = vblanks;
        if (measured_ms > 500 || passed > 30) { given = vblanks; usual = apart; return 0; }    // loading
        if (passed > MOST) { given = vblanks; return MOST; }                                    // a stall: the game drops the rest too
        usual += (passed - usual) * 0.125;                                                      // of the last frames
        int steps = (int)(usual + 0.5);
        const int64_t owed = (int64_t)(vblanks - given) - steps;                                // after this frame
        if (owed > 3) steps += owed > 8 ? 2 : 1;
        else if (owed < -2) steps--;
        steps = steps < 1 ? 1 : steps > MOST ? MOST : steps;
        given += steps;
        if (vblanks > given + 60) given = vblanks - 60;                                         // slower than the game can follow
        return steps;
    }

private:
    static constexpr int MOST = 4;
    bool started = false;
    uint64_t given = 0, last = 0;
    int chosen = 0;
    double usual = 1;
};
