#ifndef __TUROK1_H__
#define __TUROK1_H__

#include <cstdint>
#include <string_view>

#include "recomp.h"

namespace recomp::config {
    class Config;
}

namespace t1 {
    inline constexpr std::u8string_view program_id = u8"TurokRecompiled";
    inline constexpr std::string_view program_name = "Turok: Recompiled";

    // The versions of the game's ROM the program plays (versions.cpp).
    enum class Version { us_1_0, us_1_2 };

    // One version's recompiled code (game_code.cpp), which is in the program when the build had that ROM.
    struct GameCode {
        Version version;
        void (*register_overlays)();
        void (*entrypoint)(uint8_t* rdram, recomp_context* ctx);
    };
    bool add_game_code(const GameCode& code);
    // Null when the build didn't have the version's ROM.
    const GameCode* game_code(Version version);

    // The version's code sections, given to the runtime before it starts.
    void register_overlays(Version version);
    // The version whose ROM the player has is about to run: its addresses (addresses.h) and its functions, the main
    // program's at 0x80001300, where the boot code unpacks it.
    void start_version(Version version);

    // The patches over the game's functions (register_patches.cpp).
    void register_patches();

    // The settings (config.cpp): RecompFrontend's tabs.
    void init_config();

    // The Graphics tab's Field of View (field_of_view.cpp, with us.toml's hooks in the camera and the weapon's draw),
    // before the config is finalized.
    void add_field_of_view_option(recomp::config::Config& graphics);
}

#endif
