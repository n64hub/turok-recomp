// The demos the title plays when it's left alone, for us.toml's hooks.
//
// A demo is a level and what its recording's pads and frames were, not where its player went: the struct at 0x8012889C
// has each frame's buttons and stick and the count of retraces the frame took. So a demo goes where it was recorded
// going only if the game does with each frame's pad what it did as it was recorded. What these hooks change in how a
// player looks is left out while one plays.
//
// The word at +0x8 of the struct is set while a demo plays.

#include "recomp.h"

extern "C" int t1_demo_playing(uint8_t* rdram) {
    constexpr uint32_t kDemo = 0x8012889C;
    return MEM_W(0x8, (gpr)(int32_t)kDemo) != 0;
}
