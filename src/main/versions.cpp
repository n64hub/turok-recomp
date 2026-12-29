// The versions of the game's ROM the program plays, USA 1.0 and 1.2: each one's recompiled code is its own
// (game_code.cpp), and everything else is one for both, with what differs, where the game's data and functions are, in
// the table here.

#include <cstdio>
#include <vector>

#include "addresses.h"
#include "turok1.h"
#include "turok_engine.h"
#include "librecomp/overlays.hpp"

namespace {
    struct Row {
        uint32_t t1_addresses::* field;
        uint32_t us_1_0;
        uint32_t us_1_2;
    };

    constexpr Row table[] = {
        //                                      USA 1.0     USA 1.2
        { &t1_addresses::main_size,             0xF7D20,    0xF7E70 },
        { &t1_addresses::clock_rate,            0x800EE420, 0x800EE570 },
        { &t1_addresses::view_projection,       0x801195F4, 0x80119744 },
        { &t1_addresses::view_matrix,           0x800FA310, 0x800FA460 },
        { &t1_addresses::camera_to_world,       0x801195B4, 0x80119704 },
        { &t1_addresses::cinematic,             0x80112B78, 0x80112CC8 },
        { &t1_addresses::demo,                  0x8012889C, 0x801289EC },
        { &t1_addresses::pad_data,              0x801198E0, 0x80119A30 },
        { &t1_addresses::retraces_a_frame,      0x8011987C, 0x801199CC },
        { &t1_addresses::retraces_since_swap,   0x800F9CA0, 0x800F9DF0 },
        { &t1_addresses::transform_point,       0x800156A4, 0x800157A4 },
        { &t1_addresses::pyramid_planes,        0x80084740, 0x80084890 },
        { &t1_addresses::ground_box,            0x80018A18, 0x80018B18 },
        { &t1_addresses::points_in_planes,      0x8008487C, 0x800849CC },
    };

    t1_addresses addresses{};

    // In a function: game_code.cpp's objects add theirs before main, in no set order.
    std::vector<t1::GameCode>& codes() {
        static std::vector<t1::GameCode> added;
        return added;
    }

    // The version whose code sections the runtime has.
    const t1::GameCode* registered = nullptr;
}

extern "C" const t1_addresses* const t1_address = &addresses;

bool t1::add_game_code(const GameCode& code) {
    codes().push_back(code);
    return true;
}

const t1::GameCode* t1::game_code(Version version) {
    for (const GameCode& code : codes()) {
        if (code.version == version) {
            return &code;
        }
    }
    return nullptr;
}

void t1::register_overlays(Version version) {
    registered = game_code(version);
    registered->register_overlays();
}

// The main program is in the section table at ROM 0x800000, past the end of the real ROM, where tools/unpack_main.py
// puts it for the recompiler: the game itself unpacks it from the packed block at ROM 0x783690 into 0x80001300, so no
// DMA of the section's ROM range ever loads it. Its functions are registered at 0x80001300 here for the calls through
// pointers, as a DMA of it would.
void t1::start_version(Version version) {
    for (const Row& row : table) {
        addresses.*row.field = version == Version::us_1_0 ? row.us_1_0 : row.us_1_2;
    }
    if (registered != game_code(version)) {
        // The runtime was given the other version's sections before the player's ROM was known, and has loaded its boot
        // code's functions: this version's take their place, as recomp::start has them loaded.
        register_overlays(version);
        recomp::overlays::init_overlays();
        load_overlays(0x1000, (int32_t)turok::boot_load_address, 0x100000);
    }
    load_overlays(0x800000, (int32_t)0x80001300u, addresses.main_size);
}
