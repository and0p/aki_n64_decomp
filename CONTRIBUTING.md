# Contributing

## Build and check

You need CMake 3.20+, Ninja, a C++17 compiler (GCC and Clang are used; MSVC builds too) and Python
3.11+ (for `tomllib`). IDA Pro with Hex-Rays is needed only to rebuild the function databases; every
check that runs under CTest works without it.

```bash
cmake --preset native
cmake --build --preset native
ctest --preset native
```

The build makes one static library per game (`nomercy_decomp`, `wm2000_decomp`, `revenge_decomp`,
`worldtour_decomp`, `vpw2_decomp`). The tests check that every generated file is what its generator
makes from the symbol files (headers, the WM2000 state dispatch, the concordance, the status pages)
and, for No Mercy, run the static checks against the machine code. The static checks skip when the
IDA build is not present locally.

When a check fails because something is stale, run the generator it names rather than editing the
output.

## What goes where

- `games/<game>/symbols/`: names, prototypes, descriptions, confidence, `types.h`, enums. The source
  of truth; everything else is generated from it or points at it. Format and rules:
  [docs/methodology/symbol_files.md](docs/methodology/symbol_files.md).
- `games/<game>/src/`: the decompilation. Conventions:
  [docs/methodology/decomp_conventions.md](docs/methodology/decomp_conventions.md).
- `games/<game>/docs/`: notes per system. Point at symbol names rather than repeating tables.
- `games/<game>/provenance/`: records of how the decompilation was made (batch plans, per-function
  logs, audits). The notes in `docs/` describe the game as it is; history goes here or stays in git.
- `docs/QUESTIONS.md`: open questions, grouped by how to settle them.
- No ROMs or dumps, and no art from one: models, textures, animation poses, sound, music. No RAM
  snapshots or IDA databases either. Those live in the git-ignored `_local/`. Constants from
  the game are fine.

## Decompiling functions

The batch workflow (pairing a game's functions with an earlier game's, writing each against its own
machine code, auditing, integrating, reporting) is in
[docs/methodology/workflow.md](docs/methodology/workflow.md). For a single function:

1. `py tools/sym/sym.py --game G code NAME` for the pseudocode with names applied,
   `py tools/decomp/mips_dis.py --game G NAME` for the disassembly (read both: the asm shows float order).
2. Write it in the house style, in the file its system (or its counterpart) is in, tagged `// N64 0x...`.
3. Name any address, value or bit it uses in the symbol files and regenerate the headers.
4. Build, run `ctest`, and for No Mercy `py tools/decomp/static_checks.py --gate`.
5. `py tools/decomp/decomp_status.py` (No Mercy) so the symbol entry records where the function lives.

Every claim in a comment should be checkable against the machine code or a recording. Say what the code
does, not what it might be for, unless the evidence is named.

## Replays

Input replays are decomp-dj segments under `games/<game>/replays/`: a `config.toml` that pins the ROM
hash and the emulator core, and `segments/` holding hash-linked inputs. They contain controller
inputs and hashes; segments tagged `poked` also hold the bytes written to RAM to set a situation up,
which for a move given to a wrestler are its 36-byte move records. They hold no art, so they can be
contributed freely. The format and the recorder are decomp-dj's; `games/nomercy/replays/config.toml`
shows the pinned ROM and core for No Mercy.

## Pull requests

One change set per topic: a batch of functions, a renaming pass, a doc. Run the checks first. Note in
the description what was checked against the machine code and what was not.
