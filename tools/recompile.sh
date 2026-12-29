#!/usr/bin/env bash
# Generates RecompiledFuncs/ from the ROMs in roms/, one or both of turok1.us.z64 (USA 1.0) and turok1.us_1_2.z64 (USA
# 1.2): the program plays the versions it was built from. For each, the main program is unpacked out of the ROM first
# (tools/unpack_main.py, roms/<rom>.recomp.z64), then the game's code is written from the symbols in syms/ with
# N64Recomp (us.toml, or the copy of it tools/version_toml.py writes for 1.2) into RecompiledFuncs/<version>/. The audio
# microcode is the same in both, written once with RSPRecomp (aspMain.us.toml, RecompiledFuncs/aspMain_rsp.cpp).
# RecompiledFuncs/ is wiped and written again, and the game's CMake configure needs it; a file that comes out the same as
# before keeps its old time, so a build recompiles only the ones that changed. N64Recomp and RSPRecomp are the ones the
# runtime pins, built by tools/build_n64recomp.sh, which takes the arguments.
#
# Usage: tools/recompile.sh [cmake arguments, e.g. -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl]
set -euo pipefail
cd "$(dirname "$0")/.."
versions=()
[ ! -f roms/turok1.us.z64 ] || versions+=(us_1_0)
[ ! -f roms/turok1.us_1_2.z64 ] || versions+=(us_1_2)
[ ${#versions[@]} -gt 0 ] || { echo "no roms/turok1.us.z64 or roms/turok1.us_1_2.z64 (README, Building)" >&2; exit 1; }
bash tools/build_n64recomp.sh "$@"
if command -v python3 > /dev/null; then python=(python3); else python=(py -3); fi
old="$(mktemp -d)"
trap 'rm -rf "$old"' EXIT
mkdir -p RecompiledFuncs
mv RecompiledFuncs "$old/"
mkdir RecompiledFuncs
: > recomp.log
run() { "$@" >> recomp.log 2>&1 || { tail -20 recomp.log; exit 1; }; }
for version in "${versions[@]}"; do
    "${python[@]}" tools/unpack_main.py "$version"
    game=us.toml audio=aspMain.us.toml
    if [ "$version" != us_1_0 ]; then
        "${python[@]}" tools/version_toml.py "$version" us.toml aspMain.us.toml
        game=us.$version.toml audio=aspMain.us.$version.toml
    fi
    generated=RecompiledFuncs/$version
    mkdir "$generated"
    run build/n64recomp/N64Recomp "$game"
    # The ROM's name and entry point, which nothing here asks for, under the same names in each version.
    rm -f "$generated/lookup.cpp"
    # Both versions are in one program, so 1.2's functions take its name after theirs. The generated code includes this
    # first (us.toml's recomp_include), and 1.0's keep their names.
    {
        echo "// Written by tools/recompile.sh: this version's names for its functions."
        if [ "$version" != us_1_0 ]; then
            cat "$generated"/*.c | sed -nE "s/^RECOMP_FUNC void (\w+)\(.*/#define \1 \1_$version/p" | LC_ALL=C sort
        fi
    } > "$generated/names.h"
    if [ -f RecompiledFuncs/aspMain_rsp.cpp ]; then mv RecompiledFuncs/aspMain_rsp.cpp "$old/aspMain_rsp.cpp"; fi
    run build/n64recomp/RSPRecomp "$audio"
    if [ -f "$old/aspMain_rsp.cpp" ]; then
        cmp "$old/aspMain_rsp.cpp" RecompiledFuncs/aspMain_rsp.cpp ||
            { echo "the versions' audio microcodes differ: the program has one for both" >&2; exit 1; }
    fi
done
find RecompiledFuncs -type f | while read -r f; do
    prev="$old/$f"
    if cmp -s "$f" "$prev"; then touch -r "$prev" "$f"; fi
done
echo "RecompiledFuncs: ${versions[*]}"
