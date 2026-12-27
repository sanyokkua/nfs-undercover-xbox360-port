// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
// For tests: X360_AUTOPILOT=1 lets the game's own driver steer the player's car, and the log tells starts, laps and finishes.
// The functions are those behind the game's scripts (group "Game", registered by name in 0x83067E00 and after).
#include "autopilot.h"
#include "host/motion_log.h"
#include "x360.h"
#include <cmath>
#include <cstring>

PPC_EXTERN_FUNC(sub_825B1B18);              // ForceAIControl(player from 1)
PPC_EXTERN_FUNC(sub_825B26F8);              // PlayerSteer(f1)
PPC_EXTERN_FUNC(sub_825B2760);              // PlayerGas(f1)
PPC_EXTERN_FUNC(sub_825B27C8);              // PlayerBrake(f1)
PPC_EXTERN_FUNC(sub_825B2830);              // PlayerHandBrake(f1)
PPC_EXTERN_FUNC(sub_825B1A20);              // the car of a local player (from 1)
PPC_FUNC_IMPL(__imp__sub_825AE908);         // NotifyRaceFinished
PPC_FUNC_IMPL(__imp__sub_825AE6C0);         // NotifyLapFinished
PPC_FUNC_IMPL(__imp__sub_8279DEC0);
PPC_FUNC_IMPL(__imp__sub_825AF920);         // StartRace

static float sim_time() { return *guest<bef32>(0x831BB268); }

static uint32_t players_car(const PPCContext &ctx, uint8_t *base)
{
    PPCContext own = ctx;                   // the caller's registers stay as they are
    own.r3.u64 = 1;
    sub_825B1A20(own, base);
    return own.r3.u32;
}

// X360_TEST_DRIVE=1: the same drive every time, by the world's time since the last scene the game drew.
static void test_drive(const PPCContext &ctx, uint8_t *base)
{
    PPCContext own = ctx;
    static float start;
    if (*guest<be32>(0x8370D7C0)) start = sim_time();
    const float t = sim_time() - start;
    const auto set = [&](PPCFunc *function, float value) { own.f1.f64 = value; function(own, base); };
    set(sub_825B2760, t > 15 && t < 16 ? 0.0f : 1.0f);              // gas
    set(sub_825B27C8, t > 15 && t < 16 ? 1.0f : 0.0f);              // brake
    set(sub_825B2830, t > 10 && t < 10.5f ? 1.0f : 0.0f);           // handbrake
    set(sub_825B26F8, t < 5 ? 0 : 0.2f * sinf(t * 0.8f));           // steering
}

// X360_CAR_LOG=1: time, place and speed of the player's car before every world step (1/60 s), to compare runs.
static bool car_place(const PPCContext &ctx, uint8_t *base, bool log)
{
    const uint32_t car = players_car(ctx, base);
    if (!car) return false;
    const auto method = [&](PPCContext &c, uint32_t at) { c.r3.u64 = car; (PPC_LOOKUP_FUNC(base, *guest<be32>(*guest<be32>(car) + at)))(c, base); };
    PPCContext own = ctx;
    own.r1.u32 -= 256;                      // the second method writes the speed there
    own.r4.u64 = own.r1.u32 + 128;
    const bef32 *speed = guest<bef32>(own.r4.u32);
    method(own, 96);
    PPCContext other = ctx;
    method(other, 88);
    const bef32 *at = guest<bef32>(other.r3.u32);
    const float now[3] = {at[0], at[1], at[2]};
    if (motion_log_on())
    {
        static float before[3];
        motion_log.step(hypotf(hypotf(now[0] - before[0], now[1] - before[1]), now[2] - before[2]));
        memcpy(before, now, sizeof now);
    }
    if (log) x360_log("car", "%.3f %.4f %.4f %.4f  speed %.4f %.4f %.4f", sim_time(), now[0], now[1], now[2], (float)speed[0], (float)speed[1], (float)speed[2]);
    return speed[0] != 0 || speed[1] != 0;
}

PPC_FUNC(sub_8279DEC0)                      // begins one step of the world
{
    static const bool test = x360_env("TEST_DRIVE"), log = x360_env("CAR_LOG");
    if ((log || test || motion_log_on()) && car_place(ctx, base, log) && test) test_drive(ctx, base);
    __imp__sub_8279DEC0(ctx, base);
}

void autopilot_frame(PPCContext &ctx, uint8_t *base)
{
    if (motion_log_on()) motion_log.frame();                // the world's part of the frame before is over; it is drawn on a thread of its own
    static const bool on = x360_env("AUTOPILOT");
    static int frames;
    if (!on || ++frames % 60) return;
    PPCContext own = ctx;
    own.r3.u64 = 1;
    sub_825B1B18(own, base);
}

PPC_FUNC(sub_825AF920)
{
    x360_log("race", "start at %.2f s", sim_time());
    __imp__sub_825AF920(ctx, base);
}
PPC_FUNC(sub_825AE6C0)
{
    x360_log("race", "lap done at %.2f s, racer %08X", sim_time(), ctx.r3.u32);
    __imp__sub_825AE6C0(ctx, base);
}
PPC_FUNC(sub_825AE908)
{
    x360_log("race", "finish at %.2f s, racer %08X", sim_time(), ctx.r3.u32);
    __imp__sub_825AE908(ctx, base);
}
