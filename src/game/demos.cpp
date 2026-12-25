// The demos the title plays when it's left alone, for us.toml's hooks.
//
// A demo is a level and what its recording's pads and frames were, not where its player went: the struct at 0x8012889C
// has each frame's buttons and stick and the count of retraces the frame took. So a demo goes where it was recorded
// going only if the game does with each frame's pad what it did as it was recorded. What the hooks change in how a
// player looks is left out while one plays, and so is the Field of View, as in a cinematic.
//
// Which objects are in view counts too: the objects' draw (func_8001C928) sets 0x10000 in the word at an object's
// +0x130 when it passes the camera's box (0x800F9D70) and planes (0x800F9CE0), and clears it when it doesn't, and the
// game then moves and animates an object out of view otherwise than one in it. Both are taken from a view pyramid the
// engine widens (turok_widen_frustum), for a picture wider than 4:3 and for the margin the frames drawn between the
// game's need, so an enemy beside the screen the demo was recorded on would stand elsewhere than it did, and the player
// walk into it. So while a demo plays, what the widened pyramid takes in is drawn all the same, and what the word says
// is in view is what the game's own does.
//
// The word at +0x8 of the struct is set while a demo plays.

#include <cstring>

#include "recomp.h"

extern "C" {
    void func_800156A4(uint8_t* rdram, recomp_context* ctx); // a point (a1) through a matrix (a0), to a2
    void func_80084740(uint8_t* rdram, recomp_context* ctx); // a view pyramid's planes, to a0
    void func_80018A18(uint8_t* rdram, recomp_context* ctx); // the box on the ground of a1 points at a2, to a0
    void func_8008487C(uint8_t* rdram, recomp_context* ctx); // whether any of a1 points at a2 is in the planes at a0
}

namespace {
    constexpr uint32_t kCameraToWorld = 0x801195B4;

    // The game's own view, as the camera last made it: six planes (a point and a normal each), and the box's low x and
    // z, then its high ones.
    constexpr uint32_t kPlaneWords = 6 * 6;
    uint32_t own_planes[kPlaneWords];
    float own_box[4];
    bool own_view = false;

    // What the hooks keep in the game's memory for the functions they call, under the stack the game is using, and
    // above the one those functions use.
    constexpr uint32_t kStack = 0x200;
    constexpr uint32_t kPoints = 0x40;
    constexpr uint32_t kPlanes = 0x80;
    constexpr uint32_t kBox = 0x110;

    gpr address(uint32_t value) {
        return (gpr)(int32_t)value;
    }
}

extern "C" int t1_demo_playing(uint8_t* rdram) {
    constexpr uint32_t kDemo = 0x8012889C;
    return MEM_W(0x8, address(kDemo)) != 0;
}

// The camera (func_80037E3C) has made its view pyramid's 5 points, in its own space, and is about to move them into the
// world and take its planes and box from them. While a demo plays, the same is done here with the points as they are,
// by the game's own functions, before the engine widens them.
extern "C" void t1_demo_view(uint8_t* rdram, recomp_context* ctx, uint32_t points) {
    own_view = t1_demo_playing(rdram) != 0;
    if (!own_view) {
        return;
    }
    const recomp_context saved = *ctx;
    const uint32_t stack = (uint32_t)ctx->r29 - kStack;
    ctx->r29 = address(stack);
    for (uint32_t offset = 0; offset < 5 * 12; offset += 12) {
        ctx->r4 = address(kCameraToWorld);
        ctx->r5 = address(points + offset);
        ctx->r6 = address(stack + kPoints + offset);
        func_800156A4(rdram, ctx);
    }
    ctx->r4 = address(stack + kPlanes);
    ctx->r5 = address(stack + kPoints);
    ctx->r6 = address(stack + kPoints + 12);
    ctx->r7 = address(stack + kPoints + 24);
    MEM_W(0x10, address(stack)) = (int32_t)(stack + kPoints + 36);
    MEM_W(0x14, address(stack)) = (int32_t)(stack + kPoints + 48);
    func_80084740(rdram, ctx);
    ctx->r4 = address(stack + kBox);
    ctx->r5 = 5;
    ctx->r6 = address(stack + kPoints);
    func_80018A18(rdram, ctx);
    for (uint32_t i = 0; i < kPlaneWords; i++) {
        own_planes[i] = (uint32_t)MEM_W(4 * i, address(stack + kPlanes));
    }
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t word = (uint32_t)MEM_W(4 * i, address(stack + kBox));
        std::memcpy(&own_box[i], &word, sizeof(word));
    }
    *ctx = saved;
}

// The objects' draw has found object in view, by the widened pyramid, and marked it so; corners is where it has the 8
// corners of the object's box. While a demo plays, the mark is taken back from one the game's own pyramid leaves out,
// by the game's own tests.
extern "C" void t1_demo_object_in_view(uint8_t* rdram, recomp_context* ctx, uint32_t object, uint32_t corners) {
    if (!own_view || !t1_demo_playing(rdram)) {
        return;
    }
    float box[4]; // the object's, on the ground: its low x and z, then its high ones
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t word = (uint32_t)MEM_W(0x120 + 4 * i, address(object));
        std::memcpy(&box[i], &word, sizeof(word));
    }
    bool in_view = own_box[0] < box[2] && box[0] < own_box[2] && own_box[1] < box[3] && box[1] < own_box[3];
    if (in_view) {
        const recomp_context saved = *ctx;
        const uint32_t stack = (uint32_t)ctx->r29 - kStack;
        for (uint32_t i = 0; i < kPlaneWords; i++) {
            MEM_W(4 * i, address(stack + kPlanes)) = (int32_t)own_planes[i];
        }
        ctx->r29 = address(stack);
        ctx->r4 = address(stack + kPlanes);
        ctx->r5 = 8;
        ctx->r6 = address(corners);
        ctx->r7 = address(corners);
        func_8008487C(rdram, ctx);
        in_view = (uint32_t)ctx->r2 != 0;
        *ctx = saved;
    }
    if (!in_view) {
        MEM_W(0x130, address(object)) &= ~0x10000;
    }
}
