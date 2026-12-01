# Virtual Pro Wrestling 2: decomp plan for the match overlay

Written 2026-11-27. Static only, like the current No Mercy work: nothing here gets run, so
"ported" means read and audited against the machine code, not replayed.

## Where it stands

ovl_d has 789 functions (435,288 bytes). By what is known about each (`_tools/sym/vpw2.sqlite`):

| | Functions | Bytes |
|--|--|--|
| Paired with a No Mercy function that is already ported, status `likely` | 381 | 209,796 |
| Paired with a ported No Mercy function, status `guess` | 172 | 116,820 |
| Read by hand (`handlers_read.toml`) | 28 | 16,840 |
| Named, but no No Mercy counterpart found | 45 | 21,788 |
| Unnamed | 163 | 70,044 |

So 553 functions, three quarters of the code, have a counterpart in `src/nomercy` that has been
ported and audited.

## Approach: port by difference from No Mercy

No Mercy's overlays were ported from the machine code alone. Here most functions can start from
the No Mercy C++ instead:

- The porting agent gets the function's disassembly and pseudocode, the C++ of its No Mercy
  counterpart, and the record layouts of both games. It writes this game's C++ and lists every
  place the two differ.
- The auditor gets the new C++ and the disassembly, not the No Mercy code, and checks it
  instruction by instruction, as in the No Mercy audit. Verified fixes are applied by the lead.
- The difference lists are a second result: a per-function record of what No Mercy changed.

Code goes in `src/vpw2/`, laid out like `src/nomercy/` (a function goes in the file its
counterpart is in). One shared engine comes later, from the two trees side by side.

## Needed before batches can start

1. **Record layouts. Done 2026-11-27** (README, "Record layouts"; `tools/sym/map_fields.py`). Before that: `symbols/vpw2/types.h` had only basic types. The wrestler record, the
   handler context and the AI record are the same structures as No Mercy's at different offsets
   (state is +0x20 here, the step +0x22, the context's own wrestler +0x3C). The map can be worked
   out mechanically from the 381 `likely` pairs (same code, different offsets), then checked by
   hand. Globals need the same: three are named today.
2. **Tools that take a game. Done 2026-11-27**, as far as the batches need: `mips_dis.py --game vpw2`,
   `audit_units.py --game vpw2`, `fields.py --game vpw2 header`, and the group cutter
   `pair_groups.py` (each function with its disassembly, pseudocode and No Mercy counterpart's
   C++). Left as they are: `hr_draft.py` (its clean-up is No Mercy's; `sym.py --game vpw2 code`
   gives the pseudocode) and `static_checks.py` (the No Mercy gate: 1,100 lines tied to its
   enums and symbols; worth adapting once there is ported code to gate).
3. **The tree. Done 2026-11-27**: `src/vpw2/` (README there) and the `vpw2_decomp` library
   target, which builds; the generated struct header's offset checks pass.
4. **A pilot. Done 2026-11-27**, see below.

Items 1 to 3 are lead work, no subagents. Item 4 is the first small run.

## Pilot (2026-11-27)

Group `p1_run_01`: ten running-state functions (1,499 instructions), now in `src/vpw2/vp_run.cpp`.
One Opus agent ported them, a second audited the result against the machine code without seeing
the No Mercy code.

- **The audit found nothing to change**: no behaviour finding, no comment finding. It read the
  five jump tables from the image itself and they agree with the port. Four doubts were
  recorded, none a provable difference.
- **Seven of the ten differ from No Mercy in more than offsets and numbers.** No ladder, cage
  or object-underfoot branches; no weapon versions of the rebound animations; damage is one call
  here where No Mercy has two (`hit_move_copy` + `apply_damage`); `walk_speed` takes three
  arguments; the corner tables hold x and z only; the bounds check runs at the start of the
  frame in the leapfrog and run dodge. All ten pairings were right.
- **Cost**: about 195,000 tokens to port and 157,000 to audit, so about 35,000 a function, three
  times the No Mercy audit's 12,000 (that one only audited). The 789 functions would come to
  roughly 28 million.
- **What it changed**: `mips_dis.py` now lists a switch's jump-table targets (the porter had to
  take them from the pseudocode); three fields the porter found were named in `types.h`
  (`Wrestler.flags_ef`, `WrestlerCtx.opp_distance` and `.facing_to_opponent`);
  `tools/decomp/port_integrate.py` puts a group's output into the tree and keeps `vp_funcs.h`.
- **Open from the pilot**: +0x58 (`state_counter` by No Mercy's name) is used as flag bits here
  and is read together with `flags86` as one 32-bit word; `run_inputs` is passed a second
  argument it does not seem to read; the leapfrog and the run dodge index the wrestlers with an
  unchecked slot (the port stops there instead); 25 animation ids in the group have no tag.
  The porter's and auditor's notes are kept in the batch folder's `out/`.

## Batches

Ten groups a batch, each group ported, audited and fixed inside the batch, then a short report
and a wait, as with the No Mercy overlays. `pair_groups.py` cuts **101 groups** (a group is at
most ten functions or 7,000 bytes of code), so about 10 batches:

1. The `likely` pairs, by system: stand / walk / run, strikes, grapples and moves, down and
   get-up, pins and holds, aerial, tag, match rules, AI. 50 groups, 384 functions.
2. The `guess` pairs. The agent first confirms or rejects the pairing; a rejected one is ported
   from the machine code alone. 26 groups, 175 functions.
3. What only this game has: the strike exchange and the mount (states 0x5A to 0x61 and their
   helpers and AI modes), using Andrew's tags, and the named functions without a ported
   counterpart. 7 groups, 67 functions.
4. The 163 unnamed and 45 unpaired functions, from the machine code alone, named as they are
   understood. 18 groups, 163 functions.

## Progress

Per-function notes (differences from No Mercy, audit doubts, fields to name, questions) are in
`port_log.md`, regenerated by `tools/decomp/port_report.py` after each batch.

| Run | Date | Groups | Functions | Audit behaviour findings | State |
|--|--|--|--|--|--|
| Pilot | 2026-11-27 | `p1_run_01` | 10 | 0 | in `src/vpw2`, builds |
| Batch 1 | 2026-11-27 | `p1_math_01`, `p1_wrestler_01`, `p1_stand_01`-`03`, `p1_walk_01`, `p1_run_02`-`04`, `p1_frame_01` | 72 | 0 (1 comment fix) | in `src/vpw2`, builds |

| Batch 2 | 2026-11-27 | the other 39 phase-1 groups and `p2_misc_01` | 310 | 2 (both fixed) | in `src/vpw2`, builds |
| Batch 3 | 2026-11-27 | 20 phase-2 groups (`p2_misc_02`-`04`, `p2_aerial_01`, `p2_ai_01`-`09`, `p2_bounds_01`, `p2_down_01`, `p2_grapple_01`-`02`, `p2_math_01`, `p2_run_01`, `p2_strike_01`) | 139 | 1 (fixed) | in `src/vpw2`, builds |
| Batch 4 | 2026-11-27 | the last 5 phase-2 groups (`p2_strike_02`, `p2_tag_01`-`02`, `p2_walk_01`, `p2_wrestler_01`), all 7 phase-3 (`p3_new_01`-`07`), `p4_unsorted_01`-`08` | 160 (2 already in the tree) | 0 (5 comment fixes) | in `src/vpw2`, builds |
| Helpers | 2026-11-28 | `p4_unsorted_09`: the six strike-exchange / mount helpers (0x8010C78C-0x8010CE50), the exchange counter 0x8010CF88, three AI deciders against a downed opponent | 10 | 0 | in `src/vpw2`, builds |
| Batch 5 | 2026-11-28 | `p4_unsorted_10`-`18` | 88 | 0 (1 comment fix) | in `src/vpw2`, builds |

After batch 5: **all 789 functions** of the match overlay are in `src/vpw2` (44,000 lines; 787
tags, as `ai_decide_engage_chance` and `ai_try_grapple` each cover a fragment symbol in front of
them), 109,163 instructions audited,
498 differ from No Mercy in more than offsets and numbers, and 11 pairings turned out
wrong (the code is ported from the machine code either way; the names need changing). The
audits found 8 behaviour differences in all, in 3 places, all fixed:

- the approach points beside a downed opponent are 16 bytes apart (`types.h` had 12);
- one apron lock-up test read `flags_f1` where the code reads `flags_f0`;
- the contact entries of `wrestler_move_step` are 44 bytes, not 48.

Subagent tokens in all: about 28 million (36,000 a function). No groups are left; the callees
still declared under "not ported yet" in `vp_funcs.h` are main-segment functions.

The tackle into the mount (states 0x5C / 0x5D) starts in the function at 0x8013A198 (No Mercy's
`grapple_start_pair`; ported in batch 5 as `func_8013A198`), called from `grapple_attempt_resolve`:
its last branch picks 0x5C / 0x5D over the lock-up 0x54 / 0x55 when the attacker's trait word
(attrs +0x30) has 0x04, the grapple is strong (flags +0x50 0x04) and it was not a tie-up (+0x50
0x200000 clear). Read from the disassembly 2026-11-28. The strike exchange's trait bit is 0x02 of
the same word; which wrestlers have either bit is not traced.

Shared pieces added at integration (`vp_host.h`): the AI pointers and `blk()`, the `Body`,
`ObjectPose` and `HudTextStyle` records, and `g_wrestler_ctx` (0x8015D970, batch 4). Hand edits made after the audits, none meant to change
what the code computes: declarations moved before jumps, casts between `Vec4 *` and `Vec3 *`,
two calls that passed an RDRAM address where a host record is expected (the values now go
through a host copy and back), the two move lists of `func_8012C36C` (host arrays, not its heap
blocks), `static` removed from two shared functions.

To do in a consolidation pass, not per batch: name the 197 fields the porters listed, rename the
11 mispaired functions, set `port` in the symbol files, settle one way of reaching the AI's
records (some batch-2 groups convert the N64 pointers themselves), and adapt the static gate.

## Not in this plan

- **The main segment** (843 functions found, 306 named). No Mercy's is ported, so the same
  method applies, after the overlay.
- **Running anything.** The emulator build loads No Mercy only. A recording-based check needs
  that extended first.
- **Missed functions.** There is no recomp dump for this game; on No Mercy the start finder
  missed 40 of 934 overlay functions, mostly pieces inside a larger one. The agents report code
  that falls outside their function.
- **Move and animation tables.** Which animations the moves use (the standing strike exchange,
  for one) is not decoded. It is data work, separate from the code.
