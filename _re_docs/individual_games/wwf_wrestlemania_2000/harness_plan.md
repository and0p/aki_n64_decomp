# WrestleMania 2000: the replay harness (plan)

Goal: check `src/wm2000` against the game the way `src/nomercy` is checked: record a match in the emulator, replay the
recording through the C++, diff field by field. Written 2026-12-13. Parts marked **built** exist and are tested
without a recording; the rest waits on akiemu changes and recordings.

## How No Mercy's harness works

**A recording (trace, `.akt`, `tools/trace/trace.py`)**: a JSON header (game, regions, the script), the whole 8 MB
RDRAM at record 0, then one record per game frame: the match tick, the emulator frame, and the bytes of every region
in `tools/trace/<game>_regions.toml` (wrestlers, the match globals, pads, model blocks, animation streams,
rng_main's state ...; about 18 KB a frame). Record k is the state after k frames. Traces are ROM-derived and live in
`_tools/traces` (git-ignored).

**Making one (emulator side)**: `tools/n64emu/akiemu.py` runs the ROM in the mupen64plus_next libretro core and serves
the debug HTTP API (`tools/recomp_dbg/akidbg.py`). Per game it needs:
- the ROM and a **frame boundary**: No Mercy counts a frame when `__osViNext` (pointer at 0x80054BF4) gets a new
  framebuffer (+4), the fallback before the overlay is loaded;
- `--no-idle-rng`: NOPs the idle thread's `jal rng_main` (0x80000570), so rng_main only moves when game code draws;
- `--tick-hook`: rewrites match_frame's one `jal match_tick` (0x800D9DFC) to a MIPS wrapper in unused expansion RAM
  (0x807FF000; data from 0x807FF100) that counts ticks, stamps COP0 Count, and copies the pads the tick read
  (`g_pads` 0x8009EDA0, words +4 and +8 of each 12-byte record) into a ring. A frame step then ends between two
  whole ticks;
- the input recorder (F8): logs per tick the pads from the ring and an RDRAM CRC per frame, and writes a save state
  plus `tools/trace/scripts/<name>.json` (pads as exact `nx=`/`ny=` stick values, `load_pads`, `ram_crc`).

`tools/trace/record.py` then loads the script's state, feeds the pads frame by frame through `/pad`, steps one frame,
reads the regions (and checks the RDRAM CRC against the recording) and writes the trace. The match tick comes from
the match clock (`CLOCK` per game).

**The replay (`src/tools/nm_replay.cpp`)**: copies the trace's RAM image into `g_ram`, loads record `from`'s regions,
`state_import()` (the host variables of `nm_state.cpp`: the wrestler records byte-swapped, the WrestlerCtx with host
pointers, rng, clock, models ...). Per frame: in `--step` mode reload record k's regions and import again; always
load the `pads` region of record k+1 (pads_read runs before match_tick) and `main_misc` (rng_main) of record k and
`state_import_external()`; run `match_tick()` once (or 2-4 times when the clock moved that much); `state_export()`;
write the regions. `--free` runs on its own state from record K. Library calls are satisfied by not making them: the
match code was ported with host hooks (`host_rom_read` for the animation DMAs, which reads `--rom`; `host_sfx`,
`host_hud`, rope push, rumble). `nm_libultra.cpp` stops at NM_UNPORTED in everything but cache and video no-ops.
`NM_UNPORTED` calls a hook (`set_unported_hook`); with `--keep-going` the hook longjmps out, the frame is written as
recorded and the reasons are counted.

**The diff (`tools/trace/diff.py`)**: game-agnostic. `fields.py` lays every region out from `types.h` and the
`[[data]]` symbols with a rule per field (`exact`, `bits` for floats, `unknown` for `_unk*` and uncovered bytes,
`ignore`, overrides in `[rules]`); frames are compared by index, the first failing frame is printed with its last
values; exit 1 on a hard difference. CTest runs replay + diff per trace and mode (`tools/trace/replay_test.cmake`).
"Validated" means a recording ran the function; `nm_fncall` + `tools/decomp/fn_compare.py` call single functions on a
trace's RAM snapshots.

**No Mercy-specific**: every address in akiemu's `nomercy` entry, `G_PADS`, `TICK_CALL`/`TICK_FUNC`, record.py's
`CLOCK`, the regions file, `nm_state.cpp`'s variable table, the host hooks, `NM_ROM`. The trace format, record.py's
loop, diff.py and fields.py are shared.

## What differs in WrestleMania 2000

- The port keeps almost every global in the RDRAM image (`mem_*()` at its N64 address). Host variables are only the
  wrestler records, the AI blocks, the handler-context globals (N64 block 0x801588F0), three AI pointers and the
  match type / rules (`wm_host.h`). State import / export is therefore small, but the regions must be wider.
- The main segment is ported literally, library calls included (`wm_libultra.h`, 37 functions). The animation
  streams call `osEPiStartDma` / `osRecvMesg` themselves (wm_model.cpp), sound goes through the music library. So the
  replay must supply working library calls, which No Mercy's never needed.
- `unported()` / `trap()` abort; there is no unported hook.
- `state_handler()` (the g_state_handlers dispatch) and `cur_frame_sp()` were declared but not defined (below), and
  the AI-mode dispatch `ai_mode_run` (wm_ai.cpp) is an empty switch: every CPU wrestler stops there.
- The match clock is three s16 at 0x8016F0AC (the symbol says s32); `match_tick` is not called while paused.
- Two ROMs share id NWXE and version byte 0: V1.2 (header CRC BCACD7CB 39BFD590) is the target; akiemu's `wm2000`
  entry still names the V1.0 file.

## Addresses (V1.2, from the IDA build's image, `py tools/decomp/mips_dis.py --game wm2000 ...`)

| What | No Mercy | WrestleMania 2000 | Source |
|---|---|---|---|
| ROM | `WWF No Mercy (USA) (Rev A).z64` | `WWF WrestleMania 2000 (U) (V1.2).z64` | memory note |
| frame boundary (`FB_INDEX`) | `("ptr", 0x80054BF4, 4)` | `("ptr", 0x80049BF4, 4)` | osViSwapBuffer 0x80033140 stores the framebuffer at +4 of *0x80049BF4 |
| idle loop's `jal rng_main` | 0x80000570, 0x0C00D844 | **0x800005A4, 0x0C00C4A0** (rng_main 0x80031280) | idle_thread 0x800004D0 |
| rng_main state | 0x80053780 | 0x80048830 | rng_main |
| `jal match_tick` (`TICK_CALL`) | 0x800D9DFC | **0x800E1CD0** (nop in the delay slot) | match_run 0x800E1BC0 |
| match_tick (`TICK_FUNC`) | 0x80114514 | 0x801226A0 | |
| `G_PADS` (12-byte records, held at +4) | 0x8009EDA0 | 0x80095180 | pads_read 0x80004628 (code addresses 0x80095180 + 4) |
| match clock | s32[3] 0x8016B930 | s16[3] 0x8016F0AC | clock_tick (wm_frame.cpp) |
| PI manager active | | 0x800484D0 | osEPiStartDma 0x8002A700 |
| `__osThreadTail` | | 0x80048860 | osCreateMesgQueue 0x80031840 |

## Steps, in order

| # | Step | Needs | Size | Status |
|---|---|---|---|---|
| 1 | `state_handler()`: generated from g_state_handlers (0x8014CD00, 189 entries) and the `// N64` lines: `tools/trace/gen_wm_dispatch.py` writes `src/wm2000/wm_states.cpp`; CTest `wm_states_dispatch` keeps it current. All 189 entries have a ported handler | static | done | **built** |
| 2 | `cur_frame_sp()` stub (`src/wm2000/wm_main_unported.cpp`, as No Mercy's) | static | done | **built** |
| 3 | Host boundary split in CMake: `wm2000_core` (OBJECT) = everything but `wm_libultra.cpp` + `wm_main_unported.cpp`; `wm2000_decomp` = core + those stubs (as before); `wm_replay` / `wm_harness_test` = core + `src/tools/wm_replay_host.cpp` | static | done | **built** |
| 4 | State import / export (`src/wm2000/wm_state.h/.cpp`): the records via `kWrestlerSwap` / `kAiBlockSwap`, the context bytes / halfwords, the seven record-pointer words (slot -1 kept as the address before the array; a word naming no record written back unchanged), the AI block pointer, match type / rules | static | done | **built**, round-trip tested |
| 5 | The replay's library (`src/tools/wm_replay_host.cpp`): message queues on their RDRAM records (from the machine code), osEPiStartDma as an immediate ROM copy + completion message, bcopy / bzero, virt_to_phys (KSEG0/1), cache and VI no-ops, osSetIntMask; the music library reports to a hook and returns 0; cur_frame_sp gives a scratch frame below 0x807FE000; gu matrix functions, controller, rumble, threads, boot stop | static | done | **built**, queues / DMA tested |
| 6 | Shared trace reader / writer `src/tools/akt_trace.h` (header-only, game-agnostic); `wm_replay` (`src/tools/wm_replay.cpp`) mirroring nm_replay: `--step/--free/--from/--frames/--rom/--keep-going`, pads from record k+1, rng_main from k, multi-tick records by the s16 clock, V1.2 check by header CRC; `--keep-going` catches SIGABRT (see step 8) | static | done | **built**, smoke-run on a synthetic trace |
| 7 | Regions: `tools/trace/wm2000_regions.toml` now lists wrestlers, ai_blocks, match_a (0x801588F0, 0x2D0), match_b (0x80166CC0, 0x368), match_c (0x80168430), match_d (0x8016EA70, 0x700), pads, models (0x800974F0, 4 x 2480), anim_streams (0x8005B120), main_misc (rng_main, ignored): 19.3 KB a frame. `fields.py` now leaves `[[data]]` entries whose type types.h lacks to the region's `gap_rule` ("exact" here) instead of failing; No Mercy's field list is unchanged. `record.py` knows the wm2000 clock | static | done | **built**; revise after the first recording |
| 8 | An unported hook in `wm_host.cpp` (`set_unported_hook`, as nm_state.cpp: 6 lines), so `--keep-going` counts the reasons instead of catching SIGABRT | static, but edits an existing src/wm2000 file | XS | to do (left out: this task touched src/wm2000 only with new files) |
| 9 | AI-mode dispatch: `ai_mode_run` (wm_ai.cpp) is an empty switch; `py tools/trace/gen_wm_dispatch.py --modes` matches 124 of 125 g_ai_modes entries (0x8014D960) to ported functions. Generate the switch the same way (extend gen_wm_dispatch.py to write it into its own file and drop the empty one) | static; wm_ai.cpp was being edited by another task | S | to do; without it every CPU slot stops the replay |
| 10 | akiemu: the `wm2000` entry gets `rom="WWF WrestleMania 2000 (U) (V1.2).z64"`, `FB_INDEX=("ptr", 0x80049BF4, 4)`, `IDLE_RNG_CALL=0x800005A4`, `JAL_RNG_MAIN=0x0C00C4A0`, `TICK_CALL=0x800E1CD0`, `TICK_FUNC=0x801226A0`; `G_PADS` becomes per game (0x80095180); the F8 recorder's and `--tick-hook`'s "No Mercy only" checks take the game's entry; `record.py` default game | static edit to tools/n64emu (not touched here) | S (30-50 lines) | to do |
| 11 | Check the emulator assumptions: that WM2000 leaves 0x807FF000-0x807FFFFF (and the replay's scratch 0x807FC000-0x807FE000) untouched; that the hooked call is the only match_tick call per frame; one tick per step (`ticks_in_frame`); a recorded script replays with `RAM matches the recording` | **an emulator run** | S | blocked on Andrew |
| 12 | First recordings: a 1P-vs-2P singles match (both human, so no AI mode is reached) walking, running, strikes, a grapple, a pin; then CPU opponents once step 9 is in | **recordings** | M | blocked on Andrew |
| 13 | Replay, fix: expect first failures in what the static port could not see (field rules for the model blocks, sound-handle words, stack-frame words, the HUD / camera words to mark `unknown`), then real port bugs | recordings | M-L (open ended, as No Mercy's was) | blocked |
| 14 | Exact ports of the gu matrix functions (guRotateF, guLookAtF, guOrthoF, guPerspectiveF, guMtxCatF, guNormalize) from their machine code, if a replay reaches them (most callers are drawing code outside match_tick) | static + recording to confirm | S each | when reached |
| 15 | `wm_fncall` (nm_fncall for single functions on snapshots) and a validation measure (which functions a recording ran: a marked build, as No Mercy's) | static, then recordings | M | after 13 |
| 16 | Move nm_replay onto `akt_trace.h` (its reader is the same code) | static | XS | optional |

Size overall: steps 1-7 done (about 900 lines). Steps 8-10 are small and static (half a day). Step 11-13 needs
Andrew; the first working step-mode replay of a human-vs-human recording is likely a day or two of fixes after the
first trace, the rest as long as the fixes take.

## The link, and what it surfaced

Linking `wm2000_decomp` into an executable (with every object pulled in) left **2 undefined decompilation
symbols**, both now defined: `wm2000::state_handler(s32)` (the state-table dispatch, generated) and
`wm2000::cur_frame_sp(u32)` (a host stub). Nothing else declared and called was missing. What the link does not show
is code that is defined but stops:
- the 37 library functions of `wm_libultra.h`, all stubs (10 music library, 9 libultra I/O and messages, 4 controller,
  6 gu matrix, 2 rumble, 2 threads, 3 VI, osSetIntMask). The replay host makes 12 exact, 10 (music) inert and leaves
  15 stopping;
- 215 `WM_UNPORTED` stops in the ported code itself, about 130 of them range guards (an index the original uses
  unchecked: a slot of -1, a table index) and the rest paths the port did not translate (named per function), plus
  the empty `ai_mode_run`.
Static reachability says little: with `-ffunction-sections`/`--gc-sections`, 1214 of 1268 functions stay reachable
from `match_tick` (the state table and the match-load paths reach nearly everything, every library stub included),
so which stops matter is for the replay to show.

## Needed from Andrew

1. OK to edit `tools/n64emu/akiemu.py` (step 10) and to add the unported hook to `wm_host.cpp` (step 8).
2. An emulator run to check the assumptions (step 11), then recordings (step 12): a save state a few seconds into a
   singles match (1P vs 2P first), and F8 recordings from it, with
   `py tools/n64emu/akiemu.py --game wm2000 --no-idle-rng --tick-hook --size 2 --state <file>`.
3. Whether the regions should start wider (the whole overlay bss 0x80153F10-0x8016F170, about 110 KB a frame) for the
   first traces, so step mode does not drift in RAM the compact set leaves out; the compact set is the default.

## Commands

```
cmake --build _build/native --target wm_replay wm_harness_test
ctest --preset native -R wm_
py tools/trace/gen_wm_dispatch.py            # regenerate src/wm2000/wm_states.cpp
py tools/trace/gen_wm_dispatch.py --modes    # the AI-mode table against the ported functions
# once akiemu knows wm2000 (step 10) and a script exists:
py tools/trace/record.py --port 5671 --script tools/trace/scripts/wm_<name>.json _tools/traces/wm_<name>.akt
_build/native/wm_replay.exe _tools/traces/wm_<name>.akt _tools/traces/out.akt --step --rom "_roms/WWF WrestleMania 2000 (U) (V1.2).z64"
py tools/trace/diff.py _tools/traces/wm_<name>.akt _tools/traces/out.akt
```
