"""Writes another ROM version's copy of a TOML file that holds more than one's: a key with the version's id after it
(before_vram_us_1_2) is that version's value of the key without it, above it in the same table (before_vram). The copy
has that value in the key's place, and stands beside the file with the version in its name: us.toml's 1.2 copy is
us.us_1_2.toml, so the paths in it mean the same. The copies are not in git (tools/recompile.sh writes the ones it reads).

Usage, from the repo's root: python3 tools/version_toml.py us_1_2 us.toml [more.toml ...]
"""
import re
import sys
from pathlib import Path


def version_copy(text, version):
    out = []
    keys = {}  # this table's keys: the line of out each is on
    for number, line in enumerate(text.split("\n"), 1):
        if line.startswith("["):
            keys = {}
        key, equals, value = line.partition(" = ")
        if equals and re.fullmatch(r"\w+", key):
            base = key.removesuffix("_" + version)
            if base != key:
                if base not in keys:
                    sys.exit(f"line {number}: {key} has no {base} above it")
                out[keys[base]] = base + equals + value
                continue
            keys[key] = len(out)
        out.append(line)
    return "\n".join(out)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    version = sys.argv[1]
    for name in sys.argv[2:]:
        path = Path(name)
        copy = version_copy(path.read_text(encoding="utf-8"), version)
        path.with_suffix(f".{version}.toml").write_text(copy, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
