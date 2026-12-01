# Emulator-first replay coverage for No Mercy

2026-11-04 · Andrew · [shared doc](https://claude.ai/artifact/G1sJW28RxYxcfqUgxyuzfr)

Build a public, hash-linked tree of input replays that drives the original game in the emulator through every reachable branch, measure coverage on the original code, and check the port against that corpus later.

## The concept

Every state the game reaches is a node named by its hash, and every input replay is an edge from one node to the next. The root is power-on with a blank save. Short replays reach a few base matches, and dozens of branches grow from each, so any state can be rebuilt deterministically from public inputs alone.

```mermaid
flowchart LR
    root["Power-on<br/>blank save, pinned core"]
    singles["Singles: 1P vs 2P<br/>match start"]
    triple["1P vs CPU vs CPU<br/>match start"]
    lockup["Lock-up<br/>grapples, reversals"]
    pin["Pin and count<br/>cover, kick-out"]
    ropes["On the ropes (0x17)<br/>forced state"]
    ai25["CPU lock-up choice<br/>AI mode 25, steered roll"]
    root -- "boot + menus" --> singles
    root -- "boot + menus" --> triple
    singles --> lockup
    singles --> pin
    singles -. "poked" .-> ropes
    triple == "RNG-advanced" ==> ai25
```

Example states and edges only. A state is two hashes, and its snapshot is rebuilt locally, never committed. An edge carries inputs, RNG advances, checkpoints and the blocks it reached. Solid edges are natural, thick edges are RNG-advanced, and dotted edges are poked (synthetic, unconfirmed).

A poked edge finds a lead fast but proves nothing about real play. It counts once a natural or RNG-advanced replay reaches the same state.

## Why emulator-first

Coverage and parity are two jobs, and doing them together slows both. Building the replay tree needs only the emulator and the original code, so a replay counts even where the port is wrong or missing.

- **Parity gets cheaper, not dropped.** Every node is a state the game really reaches, so the whole tree becomes test input for fn_compare and nm_replay at once. A difference found there is a real bug, not an artifact of a forced state.
- **Pokes become a side tool.** Forcing wrestlers into states took function coverage from 390 to 622 of 839 in about 20 minutes, but its 5 differences may be unreachable. With a replay corpus, a poke finds the lead and a replay confirms it.
- **One cheap guard stays on.** nm_replay over a few base replays in CTest warns early when the port drifts, without gating coverage work.

## Measuring coverage in the original

The unit is the basic block of the original binary, a straight run of instructions with no branch in it, keyed by its N64 address. Addresses never change, while port line numbers shift with every edit. The binary has about 34,000 blocks in 1,870 functions, so one replay's coverage fits in a 4 KB bitset. The mupen64plus_next core does not report which blocks it ran, so one of these has to:

| Option | How it works | Speed | Effort | Catch |
| --- | --- | --- | --- | --- |
| MIPS interpreter (`mips_exec.py`) | Load each tick's snapshot and run the match tick in the interpreter, recording every block entered | Slowest; to be timed on one 600-tick replay | Low: it already runs the original for fn_compare | Needs a full RAM snapshot per tick from the emulator; anything stubbed (DMA, audio, OS) is not covered |
| Block hook in the core | Patch mupen64plus_next (its cached interpreter, or the dynarec's block compiler) to log each block's start address once per run | Near full speed | Medium to high: a C build of the core, pinned to one commit | A dynarec compiles blocks once, so the hook must log on execution, not compilation |
| Patch in the game | Insert a counter write at each block via a ROM or RAM patch, like `--tick-hook` | Near full speed | High: 34,000 patch sites and relocated code | Changes timing and RAM, so state hashes no longer match an unpatched run |

Recommendation: start with the interpreter and time it. If one match takes minutes, that is enough for the first corpus. Move to a core hook only if it is too slow.

gcov line coverage on nm_replay is a cheap second view, but only of the port. It cannot see a branch the port left out, so it is never the record.

## Replay format and storage

Replays and waivers are small text and go in git. Snapshots and coverage are derived data, rebuilt locally and never committed, so no game data is distributed.

- **Inputs, sparse.** One line per change: tick, pad, new state. The stick is stored as 8 directions plus neutral at full press. `wrestler_tick` only checks whether an axis is past 40, but the taunt (state 0x1B) takes the stick's `atan2` and apron moves check diagonal quadrants. An exact-value escape stays available. Space barely changes, since recorder scripts are already run-length encoded (554 ticks in about 8 KB); the gain is readable, hand-editable diffs.
- **RNG, advanced not set.** An edge may say "advance `rng_main` by N" at a tick. On hardware the idle loop does exactly that for a varying time, and we patch it out with `--no-idle-rng`, so an advance is a path real hardware can take. The limit: `chance_check` picks from a 32-entry pool filled by `rng_match`, so a rare roll may need a pool edit, which counts as poked. The port also needs each tick's `rng_main` values, because camera draws are not ported.
- **Two hashes per state.** The machine hash (BLAKE2 over all of RDRAM, about 12 ms for 8 MB) names a local snapshot and only holds on the pinned setup. The logic hash covers only the fields `fields.py` compares, under a versioned rule set. The port can compute it too, and it survives a core upgrade. Checkpoints every N ticks (CRC-32 is enough) narrow down where a replay diverged.
- **Pinned setup, recorded per replay.** Core build (`15bada8`, not the nightly `latest` the emulator README links), ROM hash (Rev A), `--tick-hook`, `--no-idle-rng`, and a blank cartridge save at the root.

| Table | Columns | Lives in |
| --- | --- | --- |
| state | logic hash, machine hash, setup id | git (hashes only) |
| replay | id, from state, to state, kind (natural, RNG-advanced, poked), inputs, checkpoints | git |
| setup | id, core build, ROM hash, flags, save | git |
| block | address, function | generated from the binary |
| waiver | address, reason (dead code) | git |
| coverage | replay, setup, block bitset | local SQLite |

Coverage stores every replay's hits, not the first hit in a run, since a bitset makes hot loops one bit per replay. The useful questions come from the bitsets: the smallest set of replays that keeps all coverage, blocks only one or two replays reach, and what a replay adds over its parent.

## Context: mapping functionality and parity so far

The port covers 839 functions, written code-first from the disassembly and pseudocode. It is checked by behaviour (both sides run on the same RAM and their fields are compared), never by byte-identical compiled output. The hard part has been inputs: the checks only work where a test state reaches the code.

**Bugs that reading the code missed.** Each was found by running both sides, and each read plausibly in the port:

| Kind | Example | Caught by now |
| --- | --- | --- |
| Float half-read | 73.539 for 73.5 and 72.3 for 72.1; the disassembler annotates only the `lui` half of a constant | Constants check |
| Neighbouring table | 0x8014D1E8 (facing along a side) used for 0x8014D1D8 (angle toward a side), in two functions | Constants check |
| Wrong enum | AI mode 95 compared against `state::Strike` (0x22) instead of 8 | Constants check |
| Missing value | match_frame_extras never passed the facing to model_animate | Only execution |
| Control flow | Early returns in AI mode 100, two steps run in one frame in mode 95, a wrong return in corner_run_step | Only execution |

**Why parity is hard to reach.**

- **Few states.** Ten traces, all from local save states. A plain run tests 390 of 839 functions; most state handlers and AI modes are never in their state on any sampled record.
- **Partial snapshots.** A trace stores one 8 MB image, then only the tracked regions (21 KB) per frame. Pointers into untracked memory stay at their record-0 values, so 14 states crash the original when entered without their setup (a null rope or object pointer).
- **Arguments.** 92 functions take a parameter with no known values, and 217 are static or take types nm_fncall cannot pass, so they are reached only through callers.
- **Timing and RNG.** Recordings once caught four-wrestler matches mid-tick until `--tick-hook`. The old tag trace still gives false differences. `rng_main` is drawn by the unported camera, so the port takes it from the trace each frame.
- **Unported code.** nm_replay stops a frame where it reaches unported code; the four-CPU tag trace runs 1,085 of 1,500 frames.
- **Thin matches.** About 100 functions run only in calls that change nothing (font, HUD, checks that say no). A match there proves little.

## First steps and open questions

1. Pin the core: record the checksum of the `15bada8` DLL and point the emulator README at it.
2. Boot to a singles match twice and compare hashes, then once on a second machine. Menus need the recorder to count VIs, not match ticks. Nothing is built on the tree until this holds.
3. Time the interpreter's block coverage on one 600-tick replay.
4. Write the replay format and a `materialize HASH` tool, with one root and two child replays.
5. Add per-replay coverage and the SQLite index; publish the current gap list for collaborators.
6. Convert the 85 existing recordings into local-only roots, measure what each adds, and re-record the smallest set that keeps it from boot.
7. Add a coverage-guided fuzzer: from a state, try random inputs and RNG advances, keep a child only if it reaches new blocks.

Open questions:

- Is boot-to-match deterministic across machines and on Linux and macOS? Only Windows has been tested.
- Is the interpreter fast enough, or is a core hook needed from the start?
- Should RNG-advanced edges count as validated, alongside natural ones?
- Which blocks are dead code and belong on the waiver list?
