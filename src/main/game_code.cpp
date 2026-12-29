// One version's recompiled code, handed to versions.cpp. CMakeLists.txt compiles this file once for each version in
// RecompiledFuncs/, with T1_VERSION its name and the include path its folder.

#include "names.h"
#include "turok1.h"
#include "recomp_overlays.inl"
#include "librecomp/overlays.hpp"

// The game's code sections, from N64Recomp's section table (syms/, lib/turok-engine/tools/gen_syms.py): boot, the code
// at the start of the first MB after the header, which the runtime loads at 0x80000400 as the IPL3 would, and main,
// the main program.
static void register_overlays() {
    recomp::overlays::overlay_section_table_data_t sections {
        .code_sections = section_table,
        .num_code_sections = ARRLEN(section_table),
        .total_num_sections = num_sections,
    };
    recomp::overlays::overlays_by_index_t overlays {
        .table = overlay_sections_by_index,
        .len = ARRLEN(overlay_sections_by_index),
    };
    recomp::overlays::register_overlays(sections, overlays);
}

[[maybe_unused]] static const bool added = t1::add_game_code({
    .version = t1::Version::T1_VERSION,
    .register_overlays = register_overlays,
    .entrypoint = recomp_entrypoint,
});
