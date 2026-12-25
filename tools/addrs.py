#!/usr/bin/env python3
"""The engine's address header (ps2e/game_addrs.h): reading, checking and expanding it.

Engine sources name retail functions and data by symbol (EN_memcpy, EN_DATA_gp). A game supplies one header that gives each symbol its
retail address. The ports' generators read port sources as text (prototypes, float results), so they pass engine files through
`read_source` / `expand`, which replaces the symbols the way the preprocessor will.

  addrs.py check HEADER...     every EN_ symbol the engine uses is defined here and only here, every row is used, no two share an address
  addrs.py expand HEADER FILE  print FILE with the symbols replaced
"""
import re
import sys
from pathlib import Path

ENGINE = Path(__file__).resolve().parent.parent
ROW_RE = re.compile(r"^#define[ \t]+(EN_\w+)[ \t]+(func_[0-9a-f]{8}|0x[0-9A-F]{8}u)[ \t]*$", re.M)
USE_RE = re.compile(r"\bEN_\w+")
LOCAL_RE = re.compile(r"^[ \t]*#[ \t]*(?:define|undef)[ \t]+(EN_\w+)", re.M)
TREES = ("src", "include")


def load(header):
    """{symbol: replacement text}; a malformed or repeated row is an error, never skipped."""
    text = Path(header).read_text(encoding="utf-8")
    rows = ROW_RE.findall(text)
    if len(rows) != len(re.findall(r"^#define[ \t]+EN_", text, re.M)):
        raise ValueError(f"{header}: a #define EN_ row is not `EN_name func_xxxxxxxx` or `EN_name 0xXXXXXXXXu`")
    table = dict(rows)
    if len(table) != len(rows):
        raise ValueError(f"{header}: a symbol is defined twice")
    return table


def expand(text, table):
    return USE_RE.sub(lambda m: table.get(m[0], m[0]), text)


def sources(suffixes=(".c", ".h"), engine=ENGINE):
    return sorted(p for tree in TREES for p in (Path(engine) / tree).rglob("*") if p.suffix in suffixes)


def read_source(path, table):
    return expand(Path(path).read_text(encoding="utf-8", errors="surrogateescape"), table)


def check(header, engine=ENGINE):
    table = load(header)
    used = {name for p in sources(engine=engine) for name in USE_RE.findall(p.read_text(encoding="utf-8"))}
    errors = [f"{name} is used by the engine and not defined" for name in sorted(used - set(table))]
    errors += [f"{name} is defined and no engine source uses it" for name in sorted(set(table) - used)]
    errors += [f"{p.relative_to(engine).as_posix()}: {name} is redefined; only game_addrs.h defines EN_ names"
               for p in sources(engine=engine) for name in LOCAL_RE.findall(p.read_text(encoding="utf-8"))]
    owner = {}
    for name, value in table.items():
        address = int(value.removeprefix("func_").removeprefix("0x").rstrip("u"), 16)
        if address in owner:
            errors.append(f"{name} and {owner[address]} are both 0x{address:08x}")
        owner[address] = name
        if not 0x00100000 <= address < 0x02000000:
            errors.append(f"{name}: 0x{address:08x} is outside the PS2's user memory")
    return errors


def main(argv):
    if len(argv) >= 2 and argv[0] == "check":
        failed = False
        for header in argv[1:]:
            errors = check(header)
            failed |= bool(errors)
            print(f"{header}: {'ok' if not errors else ''}")
            for e in errors:
                print(f"  {e}")
        return 1 if failed else 0
    if len(argv) == 3 and argv[0] == "expand":
        sys.stdout.write(read_source(argv[2], load(argv[1])))
        return 0
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
