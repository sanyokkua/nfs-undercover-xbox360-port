// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
// Skip Cutscenes: With a Button. The game lets the player end a film only when the save already lists it as seen, and a scene that it draws itself
// never. Here A ends both, on the game's own ways: the film player is told that its film is over, and goes on as after its last picture; the clock of
// a scene runs on to the last second within one picture, so that everything on its timeline still happens, in its order. That second plays as always.
#include "cutscenes.h"
#include "x360.h"
#include <time.h>

PPC_FUNC_IMPL(__imp__sub_823CD720);
PPC_FUNC_IMPL(__imp__sub_827AD9D8);
PPC_EXTERN_FUNC(sub_8225DFE0);
PPC_EXTERN_FUNC(sub_822D01E8);
PPC_EXTERN_FUNC(sub_82292610);
PPC_FUNC_IMPL(__imp__sub_82868C88);
PPC_FUNC_IMPL(__imp__sub_82868DB8);

std::atomic<bool> undercover_skip_cutscenes{false};

constexpr uint32_t SCENE = 0x8370D7C0;                      // the scene the game draws now (its second interface, 64 bytes into it), or 0
constexpr uint32_t PLAYER = 0x831EC270;                     // the film player (8: what it does, 5 is playing), or 0
constexpr uint32_t SCENE_TIME = 0x8374A804;                 // when the scene's clock moved last, in quarters of the processor's time base
constexpr uint32_t STEP = 49875000 / 4 / 100;               // 10 ms, as the game's own steps: it moves the clock 100 times a second
constexpr float LAST = 1;                                   // seconds of a scene that play even when it is skipped: the cars get their speed from the physics

static uint32_t scene_state(uint32_t scene) { return *guest<be32>(scene + 808); }       // 5, 6: it plays; 10: it is over
static bool plays(uint32_t scene) { return scene_state(scene) == 5 || scene_state(scene) == 6; }
static uint32_t skipped_scene;
static bool skipped_film;

static bool log_on() { static const bool on = x360_env("SCENE_LOG"); return on; }

void cutscenes_frame()
{
    const uint32_t scene = *guest<be32>(SCENE) ? *guest<be32>(SCENE) - 64 : 0;
    if (log_on())
    {
        static uint32_t before, state;
        const uint32_t now = scene ? scene_state(scene) : 0;
        if (scene != before || now != state) x360_log("scene", "%08X state %u at vblank %llu", scene, now, gpu_vblank_count());
        before = scene, state = now;
    }
    static bool held = true;                                // so that a button held from driving does not count
    const uint32_t player = *guest<be32>(PLAYER);
    const bool scene_plays = scene && plays(scene), film_plays = player && *guest<be32>(player + 8) == 5;
    skipped_film = false;
    if (!undercover_skip_cutscenes || !(scene_plays || film_plays))
    {
        held = true;
        skipped_scene = 0;
        return;
    }
    PadState pad{};
    const bool pressed = input_read(0, pad) && pad.buttons & 0x1000;
    if (pressed && !held) skipped_film = film_plays, skipped_scene = scene_plays ? scene : 0;
    held = pressed;
}

void undercover_film_over(PPCRegister &over)                // each frame while a film plays: is it over?
{
    if (!skipped_film) return;
    skipped_film = false;
    if (!over.s32) x360_log("film", "ended by the button");
    over.s64 = 1;
}

PPC_FUNC(sub_827AD9D8)                      // moves the clock of a scene on (r3: scene) by the time that went by
{
    const uint32_t scene = ctx.r3.u32;
    if (static int n; log_on() && n++ % 20 == 0)
        if (const uint32_t play = *guest<be32>(scene + 972))
        {
            const auto f = [&](uint32_t at) { return (float)*guest<bef32>(play + at); };
            x360_log("clock", "of %08X: +40 %.3f +44 %.3f +48 %.3f +52 %.3f +56 %d +60 %d +61 %d", play, f(40), f(44), f(48), f(52), (int)*guest<be32>(play + 56),
                     *guest<uint8_t>(play + 60), *guest<uint8_t>(play + 61));
        }
    __imp__sub_827AD9D8(ctx, base);
    if (scene != skipped_scene) return;
    skipped_scene = 0;
    const uint32_t play = *guest<be32>(scene + 972);
    if (*guest<be32>(scene + 968) || !play) return;         // a stand-in without animation: a moment long
    const auto time = [&](uint32_t at) { return (float)*guest<bef32>(play + at); };
    if (time(44) >= time(52) - LAST) return;
    const uint64_t begun = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
    int steps = 0;
    for (float before = -1; plays(scene) && time(44) < time(52) - LAST && time(44) > before; steps++)
    {
        before = time(44);
        be32 &last = *guest<be32>(SCENE_TIME);
        last = last - STEP;
        ctx.r3.u64 = scene;
        __imp__sub_827AD9D8(ctx, base);
    }
    for (int i = 0, count = plays(scene) ? (int)*guest<be32>(play + 280) : 0; i < count; i++)      // the cars and people are put where they are at this time
    {
        ctx.r3.u64 = *guest<be32>(play + 276) + (uint32_t)i * 208, ctx.f1.f64 = time(44);
        sub_8225DFE0(ctx, base);
    }
    if (const uint32_t sound = plays(scene) ? *guest<be32>(scene + 2264) : 0)               // its voices and music are one stream that keeps its own time
    {
        ctx.r3.u64 = *guest<be32>(sound + 8), ctx.r4.u64 = *guest<be32>(sound + 12);
        sub_822D01E8(ctx, base);                            // the number of the stream
        ctx.r4.u64 = ctx.r3.u32;
        sub_82292610(ctx, base);                            // stops the stream with this number
    }
    x360_log("scene", "went on to %.2f of %.2f s in %d steps, %.1f ms", time(44), time(52), steps, (double)(clock_gettime_nsec_np(CLOCK_UPTIME_RAW) - begun) / 1e6);
}

// X360_SCENE_LOG=1: films, scenes and every event of the game in their order, to compare a skipped run with a watched one.
PPC_FUNC(sub_823CD720)                      // runs the next waiting event (r3: queue)
{
    const uint32_t queue = ctx.r3.u32, event = *guest<be32>(queue + 8);
    if (log_on() && (int32_t)*guest<be32>(queue + 20) < 0 && event < *guest<be32>(queue + 4))
        x360_log("event", "%08X %08X %08X", (uint32_t)*guest<be32>(event), (uint32_t)*guest<be32>(event + 8), (uint32_t)*guest<be32>(event + 12));
    __imp__sub_823CD720(ctx, base);
}
PPC_FUNC(sub_82868C88)                      // starts a film
{
    if (log_on()) x360_log("film", "start at vblank %llu", gpu_vblank_count());
    __imp__sub_82868C88(ctx, base);
}
PPC_FUNC(sub_82868DB8)                      // stops the player
{
    if (log_on()) x360_log("film", "stop at vblank %llu", gpu_vblank_count());
    __imp__sub_82868DB8(ctx, base);
}
