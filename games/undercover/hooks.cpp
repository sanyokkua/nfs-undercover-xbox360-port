// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
// Places where this game needs the port's help. All addresses: USA default.xex (see docs/PORTING-undercover.md).
#include "ppc_recomp_shared.h"
#include "autopilot.h"
#include "cutscenes.h"
#include "frame_steps.h"
#include "host/host.h"
#include "x360.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <time.h>

PPC_FUNC_IMPL(__imp__sub_82617660);
PPC_FUNC_IMPL(__imp__sub_8262F438);
PPC_FUNC_IMPL(__imp__sub_8279DFF0);
PPC_FUNC_IMPL(__imp__sub_8291BAC8);
PPC_FUNC_IMPL(__imp__sub_823C57D0);
PPC_FUNC_IMPL(__imp__sub_82741E58);
PPC_FUNC_IMPL(__imp__sub_82754590);
PPC_FUNC_IMPL(__imp__sub_8275C7E8);
PPC_FUNC_IMPL(__imp__sub_8275F080);
PPC_FUNC_IMPL(__imp__sub_82761310);
PPC_FUNC_IMPL(__imp__sub_827699A8);
PPC_FUNC_IMPL(__imp__sub_8273CF78);
PPC_FUNC_IMPL(__imp__sub_8273C8A0);
PPC_FUNC_IMPL(__imp__sub_8274D358);
PPC_FUNC_IMPL(__imp__sub_82748848);

static void put(uint32_t address, float f)
{
    uint32_t v;
    memcpy(&v, &f, sizeof v);
    *guest<be32>(address) = v;
}

// ---- frame time -----------------------------------------------------------------------------------------------------------
// The main loop measures each frame and passes milliseconds (16.16) to its frame function, which rounds them to 1/3600 s and
// adds them up as seconds until a world step of 1/60 s is full. A measured time that wobbles gives frames with no step or two, and
// the rounding alone loses a step every few seconds. So a frame gets whole steps, tied to the vblanks, through all three places.

static int frame_steps;                     // of the frame that runs now; 0: the measured time is kept

PPC_FUNC(sub_82617660)                      // one frame (r3: ms)
{
    static FrameSteps frames;
    static uint64_t shown;
    const bool fixed = *guest<uint8_t>(0x831EB7B1);             // the game itself wants frames of 1/15 s now: as many as on the console
    const int apart = fixed ? 2 : (int)undercover_frame_vblanks;
    shown = gpu_wait_vblank(shown + (uint64_t)apart);           // never ahead of the screen, or the world would run too fast
    const uint64_t vblanks = gpu_vblank_count();
    const uint32_t measured = ctx.r3.u32;
    frame_steps = frames.next(vblanks, measured / 65536.0, apart);
    if (fixed) frame_steps = 0;
    if (frame_steps) ctx.r3.u64 = (uint32_t)(frame_steps * 1000.0 / 60.0 * 65536.0 + 0.5);
    static const bool log = x360_env("FRAME_LOG");
    if (log) x360_log("frame", "vblank %llu measured %.2f ms steps %d", vblanks, measured / 65536.0, frame_steps);
    autopilot_frame(ctx, base);
    cutscenes_frame();
    __imp__sub_82617660(ctx, base);
    frame_steps = 0;
}

PPC_FUNC(sub_8262F438)                      // the frame's time in 1/3600 s and in seconds
{
    const bool frame = ctx.lr == 0x826176A4;
    __imp__sub_8262F438(ctx, base);
    if (!frame || !frame_steps) return;
    *guest<be32>(0x831EB71C) = (uint32_t)frame_steps * 60;
    put(0x832652F8, (float)frame_steps / 60.0f);
}

PPC_FUNC(sub_8279DFF0)                      // the world's steps of a frame (f1: its seconds)
{
    constexpr uint32_t LEFT_OVER = 0x831EBE50;
    if (!frame_steps || ctx.f1.f64 < 0.5 / 60 || ctx.f1.f64 > 4.5 / 60) return __imp__sub_8279DFF0(ctx, base);
    put(LEFT_OVER, 0);
    ctx.f1.f64 = (float)((frame_steps + 0.02) / 60);       // a little more, as the game cuts the count off
    __imp__sub_8279DFF0(ctx, base);
    put(LEFT_OVER, 0);
}

// ---- the picture's shape ---------------------------------------------------------------------------------------------------
// Aspect Ratio: the game still draws 1280x720, and the finished picture is stretched to its shape (engine/x360/host/picture_look.h). So the
// world's projection shows more, and what is laid out for 16:9 gets narrower or lower in the middle. Nothing here acts at 16:9.
static void multiply(PPCRegister &r, float by) { r.f64 = (float)(r.f64 * by); }

void undercover_view_scale(PPCRegister &view, PPCRegister &x, PPCRegister &y)
{
    switch (*guest<be32>(view.u32 + 4))             // those the game itself widens for a wide screen: the players', their reflections, the shadow mask
    {
    case 1: case 2: case 5: case 6: case 39:
        const PictureShape s = host_picture_shape();
        multiply(x, s.x), multiply(y, s.y);
    }
}

// Menus and gauges: pixels of 1280x720 in the renderer's list 10, which one matrix brings to the picture. What fills the picture from edge to
// edge (fades, backgrounds) keeps its size; what the list holds before the front end keeps it too: the sun's flare and a black
// background. The list is filled by the game's thread and drawn by its render thread, two buffers in turn.
static uint32_t &front_end_start(uint32_t buffer) { static uint32_t starts[2]; return starts[buffer & 1]; }   // numbers of polys in the list
static uint32_t front_end_buffer(uint32_t &polys)                   // the one that is filled now
{
    const uint32_t builder = *guest<be32>(*guest<be32>(0x831EBB98) + 104), buffer = *guest<be32>(builder + 220), list = builder + 392 + 384 * buffer;
    polys = (*guest<be32>(list + 4) - *guest<be32>(list)) / 4;
    return buffer;
}
static thread_local const uint32_t *front_end_drawn;                // the first poly of the front end; null: another list is drawn
static thread_local uint32_t front_end_poly;
static thread_local PictureShape front_end_shape;                  // of the poly that is drawn now

PPC_FUNC(sub_8275C7E8)                      // builds the front end
{
    uint32_t start;
    const uint32_t buffer = front_end_buffer(start);
    front_end_start(buffer) = start;
    __imp__sub_8275C7E8(ctx, base);
}
static thread_local bool film_drawn;
PPC_FUNC(sub_8275F080)                      // draws the picture of a film over the whole screen
{
    film_drawn = true;
    __imp__sub_8275F080(ctx, base);
    film_drawn = false;
}
PPC_FUNC(sub_82761310)                      // draws a rectangle (f1, f2: left and top, f3, f4: width and height, in clip units)
{
    const PictureShape s = host_picture_shape();
    if (film_drawn && !s.original())
    {
        if (ctx.r4.u8)                      // then the game takes these for top and height
            ctx.f2.f64 = *guest<bef32>(0x820E1F00), ctx.f4.f64 = *guest<bef32>(0x820DA0E4), ctx.r4.u64 = 0;
        multiply(ctx.f1, s.x), multiply(ctx.f3, s.x), multiply(ctx.f2, s.y), multiply(ctx.f4, s.y);
    }
    __imp__sub_82761310(ctx, base);
}
PPC_FUNC(sub_827699A8)                      // draws a list (r3: builder, r5: its number)
{
    front_end_drawn = ctx.r5.u32 == 10 ? &front_end_start(*guest<be32>(ctx.r3.u32 + 216)) : nullptr, front_end_poly = 0;
    __imp__sub_827699A8(ctx, base);
    front_end_drawn = nullptr;
}
static float guest_float(uint32_t address) { return std::bit_cast<float>((uint32_t)*guest<be32>(address)); }
static void keep_what_fills(uint32_t poly, PictureShape &shape)
{
    const uint32_t vertices = *guest<be32>(poly + 176), stride = *guest<be32>(poly + 180), indices = *guest<be32>(poly + 208), count = *guest<be16>(poly + 212);
    if (*guest<be32>(poly) != 4 || !vertices || !indices) return;
    for (uint32_t i = 0; i + 2 < count; i += 3)
    {
        float low[2] = {1e9f, 1e9f}, high[2] = {-1e9f, -1e9f};
        for (uint32_t k = 0; k < 3; k++)
            for (uint32_t axis = 0; axis < 2; axis++)
            {
                const float v = guest_float(vertices + *guest<be16>(indices + 2 * (i + k)) * stride + 4 * axis);
                low[axis] = std::min(low[axis], v), high[axis] = std::max(high[axis], v);
            }
        if (low[0] <= 6.4f && high[0] >= 1273.6f) shape.x = 1;   // to .99 of the way: some covers end a little before the edge
        if (low[1] <= 3.6f && high[1] >= 716.4f) shape.y = 1;
    }
}
PPC_FUNC(sub_8273CF78)                      // draws a poly (r3)
{
    front_end_shape = PictureShape{};
    if (const uint32_t number = front_end_poly++; front_end_drawn && number >= *front_end_drawn)
    {
        front_end_shape = host_picture_shape();
        if (!front_end_shape.original()) keep_what_fills(ctx.r3.u32, front_end_shape);
    }
    __imp__sub_8273CF78(ctx, base);
    front_end_shape = PictureShape{};
}
PPC_FUNC(sub_8273C8A0)                      // copies a poly's matrix to the shader's constants (r5)
{
    const uint32_t to = ctx.r5.u32;
    __imp__sub_8273C8A0(ctx, base);
    if (front_end_shape.original()) return;
    for (uint32_t row = 0; row < 4; row++)
        for (uint32_t axis = 0; axis < 2; axis++)
            put(to + 16 * row + 4 * axis, guest_float(to + 16 * row + 4 * axis) * (axis ? front_end_shape.y : front_end_shape.x));
}

PPC_FUNC(sub_82741E58)                      // the rear-view mirror: left, top, width, height in screens
{
    const PictureShape s = host_picture_shape();
    ctx.f1.f64 = (float)((ctx.f1.f64 - 0.5) * s.x + 0.5), ctx.f2.f64 = (float)((ctx.f2.f64 - 0.5) * s.y + 0.5);
    multiply(ctx.f3, s.x), multiply(ctx.f4, s.y);
    __imp__sub_82741E58(ctx, base);
}

PPC_FUNC(sub_823C57D0)                      // how large a view shows things (f1), in pixels: the game picks its models by it
{
    const uint32_t view = *guest<be32>(ctx.r3.u32 + 4);
    __imp__sub_823C57D0(ctx, base);
    if (view == 1 || view == 2) multiply(ctx.f1, host_settings.detail_distance);
}

// The three shadow maps of the sun: 1024x1024 each, 1040 wide in the console's graphics memory. Copying them at 3x took a quarter of a frame.
static const bool shadow_maps = (gpu_options.shadow_pitch = 1040, true);

// ---- effects of the picture -------------------------------------------------------------------------------------------------
void undercover_bloom(PPCRegister &strength) { multiply(strength, host_settings.bloom); }
void undercover_vignette(PPCRegister &strength) { if (!undercover_vignette_on) strength.f64 = 0; }

PPC_FUNC(sub_8274D358)                      // lays a smeared copy of the picture over it; the game leaves it out itself when nothing moves
{
    if (host_settings.motion_blur) __imp__sub_8274D358(ctx, base);
}
PPC_FUNC(sub_82748848)                      // whether a view is drawn with depth of field
{
    __imp__sub_82748848(ctx, base);
    if (!undercover_depth_of_field_on) ctx.r3.u64 = 0;
}

// ---- sound ------------------------------------------------------------------------------------------------------------------
// The mixer drops voices when its thread took longer than its share of a console core. Here that only means that macOS ran
// something else for a moment, and a dropped engine sound stays away until the next gear.
PPC_FUNC(sub_829AA130) {}

// ---- waits for the GPU -------------------------------------------------------------------------------------------------------
// Direct3D's busy loops call this once a turn to find a hung GPU. After a short spin give the core away.
PPC_FUNC(sub_8291BAC8)
{
    static thread_local uint64_t spin_start, last_call;
    const uint64_t now = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
    if (now - last_call > 200000) spin_start = now;
    if (now - spin_start > 20000)
    {
        const timespec pause = {0, 50000};
        nanosleep(&pause, nullptr);
    }
    last_call = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
    __imp__sub_8291BAC8(ctx, base);
}

// Shadows of buildings. When a section of the map is loaded, the game joins the buildings of it into a few large pieces that only the shadow maps draw, and marks
// each joined one so that it does not draw its own shadow as well. After a visit to the garage it joins them again, while some models are not back in memory yet: those
// are left out, but still carry the mark of the first time, and had no shadow at all until the section was loaded anew. Without the old marks they draw their own.
PPC_FUNC(sub_82754590)                      // joins the buildings of a section: the pieces, the section
{
    constexpr uint32_t JOINED = 0x04000000;
    const uint32_t section = ctx.r4.u32, instances = *guest<be32>(section + 32), count = *guest<be32>(section + 36);
    for (uint32_t i = 0; i < count; i++)
    {
        be32 &flags = *guest<be32>(instances + 96 * i + 12);
        flags = flags & ~JOINED;
    }
    __imp__sub_82754590(ctx, base);
}
