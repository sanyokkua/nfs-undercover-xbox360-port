// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
// Need for Speed Undercover: what the shared host and settings menu (engine/x360/host/host.h, overlay/overlay_options.h) ask of the game.
#include <cstring>
#include "host/host.h"
#include "overlay.h"
#include "cutscenes.h"
#include "frame_steps.h"

static constexpr int WIDTH = 1280, HEIGHT = 720, SMOOTH_SCALE = 3;       // measured on an M1 Pro: 3x keeps 60 pictures a second while driving

const HostGame host_game = {"Need for Speed Undercover", nullptr};

// As in the game's own Options > Controls > Configuration, Config 1.
static const OverlayControl CONTROLS[] = {
    {ov::X3_RT, "Right trigger: accelerate", "W", nullptr},
    {ov::X3_LT, "Left trigger: brake, reverse", "S", nullptr},
    {ov::X3_LSTICK_X, "Left stick: steer", "D", "A"},
    {ov::X3_A, "A: handbrake, accept", "Space|Return|Keypad Enter", nullptr},
    {ov::X3_B, "B: nitrous, back", "Escape|Backspace|Left Alt", nullptr},
    {ov::X3_X, "X: Speedbreaker", "Left Shift", nullptr},
    {ov::X3_Y, "Y: nothing while driving", "F", nullptr},
    {ov::X3_LB, "Left bumper: look back", "Q", nullptr},
    {ov::X3_RB, "Right bumper: change view", "E", nullptr},
    {ov::X3_UP, "D-pad up: GPS map", "Up", nullptr},
    {ov::X3_DOWN, "D-pad down: race now", "Down", nullptr},
    {ov::X3_LEFT, "D-pad left", "Left", nullptr},
    {ov::X3_RIGHT, "D-pad right", "Right", nullptr},
    {ov::X3_RSTICK_Y, "Right stick: shift up, down", "I", "K"},
    {ov::X3_RSTICK_X, "Right stick", "L", "J"},
    {ov::X3_LSTICK_Y, "Left stick up, down", "Keypad 8", "Keypad 2"},
    {ov::X3_START, "Start: main menu", "P", nullptr},
    {ov::X3_BACK, "Back: reset car", "Tab", nullptr},
    {ov::X3_LCLICK, "Left stick click", "Z", nullptr},
    {ov::X3_RCLICK, "Right stick click", "C", nullptr},
};

static void paths(OverlayPaths *out)
{
    out->game = player().game.c_str(), out->saves = player().saves.c_str(), out->logs = player().logs.c_str();
}
static const OverlayGameInfo INFO = {"Need for Speed Undercover", "Xbox 360", OV_PAD_X360, paths, 0};

static const char *const ABOUT[] = {
    "Translated with XenonRecomp (hedge-dev, MIT). Full credits: the README.",
    "Not affiliated with the game's developers or publishers or with Microsoft.",
    nullptr,
};

static const char *const RATES[] = {"30 (Original)", "60"}, *const RATE_VALUES[] = {"30", "60"};
std::atomic<int> undercover_frame_vblanks{2};     // 2: 30 pictures a second, as the console shows in races
static void set_rate(int choice, int) { undercover_frame_vblanks = host_settings.picture_vblanks = choice ? 1 : 2; }
static const OverlayRow FRAME_RATE = {
    OV_GRAPHICS, "Frame rate", "Frame Rate", "Sets how many pictures the game draws each second. The cars and the race run at the same speed.",
    "60: twice as many pictures, smoother driving, and the car answers sooner.", "It needs about twice the graphics power.", RATES, 2, 0, 0, 0,
    OVERLAY_PREFIX "_FRAME_RATE", RATE_VALUES, set_rate, 0, 0, 0, 0, 0};

static const char *const OFF_ON[] = {"Off", "On (Original)"}, *const OFF_ON_VALUES[] = {"0", "1"};
std::atomic<bool> undercover_vignette_on{true}, undercover_depth_of_field_on{true};
static const OverlayRow EFFECTS[] = {
    {OV_GRAPHICS, 0, "Vignette", "Darkens the corners of the picture, as on the console.", "Off: the corners are as bright as the middle.", "None.",
     OFF_ON, 2, 1, 0, 0, OVERLAY_PREFIX "_VIGNETTE", OFF_ON_VALUES, [](int c, int) { undercover_vignette_on = c != 0; }, 0, 0, 0, 0, 0},
    {OV_GRAPHICS, 0, "Depth of Field", "Blurs what is out of focus in some scenes, as on the console.", "Off: near and far stay sharp.", "None.",
     OFF_ON, 2, 1, 0, 0, OVERLAY_PREFIX "_DEPTH_OF_FIELD", OFF_ON_VALUES, [](int c, int) { undercover_depth_of_field_on = c != 0; }, 0, 0, 0, 0, 0},
};

static const char *const SKIPS[] = {"Original", "With a Button"};
static const OverlayRow SKIP_CUTSCENES = {
    OV_TWEAKS, "Story", "Skip Cutscenes", "Lets you skip films and scenes with A, also the first time you see them.",
    "With a Button: press A. Of a scene with cars only the last second still plays. Original: only films you have seen before.", "You may miss the story and what a mission asks for.",
    SKIPS, 2, 0, 0, 1, OVERLAY_PREFIX "_SKIP_CUTSCENES", OFF_ON_VALUES, [](int c, int) { undercover_skip_cutscenes = c != 0; }, 0, 0, 0, 0, 0};

extern "C" {
const OverlayRow *overlay_game_rows(int *count)
{
    static const std::vector<OverlayRow> rows = [] {
        std::vector<OverlayRow> r = host_rows(WIDTH, HEIGHT, SMOOTH_SCALE, ROW_ASPECT | ROW_DETAIL_DISTANCE | ROW_MOTION_BLUR | ROW_BLOOM);
        for (size_t i = 0; i < r.size(); i++)
            if (r[i].group && !strcmp(r[i].group, "Frame rate"))
            {
                r[i].group = nullptr;
                r.insert(r.begin() + (long)i, FRAME_RATE);
                break;
            }
        for (size_t i = 0; i < r.size(); i++)
            if (!strcmp(r[i].label, "Bloom"))
            {
                r.insert(r.begin() + (long)i + 1, std::begin(EFFECTS), std::end(EFFECTS));
                break;
            }
        r.push_back(SKIP_CUTSCENES);
        return r;
    }();
    *count = (int)rows.size();
    return rows.data();
}
const OverlayGameInfo *overlay_game_info(void) { return &INFO; }
const OverlayControl *overlay_game_controls(int *count) { *count = sizeof CONTROLS / sizeof CONTROLS[0]; return CONTROLS; }
const char *const *overlay_game_about(void) { return ABOUT; }
}
