# No Mercy exhibition setup tree v2 (category-first)

This is the category-first setup tree built under its own `Exhibition v2 (P1 vs P2)` root. The old
`Default Rules` and v1 `Exhibition (P1 vs P2)` root segments were removed after backing up the
replay tree; their remaining child segments are still on disk. The interaction inventory is in
[`interactions.md`](interactions.md).

## Implementation status

- Root: `Exhibition v2 (P1 vs P2)`, id `403dace5-0154-4712-a1c0-e1f9be12cdbc`, 2124 frames,
  tagged `match cfg-exhibition-v2`; a TAS root from power-on, not a snapshot root.
- **26 setup nodes**, **11 turnbuckle cases**, **6 dazed cases**, **40 lock-up cases** and **16
  running cases** are saved below it. Every segment
  starts with the 4-frame buffer and is at least 30 frames; the shortest setup node is `Corner
  Lock-up` at 64 frames, and the shortest saved scenario is `Run Direction (DOWN)` at 42 frames.
- The category roots and all child setup nodes were goal-checked; the full tree revalidates, and
  the 11 turnbuckle, 6 dazed, 40 lock-up and 16 running cases pass `record.py --check`.
- The old `Default Rules` and v1 `Exhibition (P1 vs P2)` root segments were removed after the
  replay backup at `games/nomercy/replays_backup_2026-12-19_1705_before_root_deletion`; their
  remaining child segments were not removed.
- Builder: `newtree_v2.py`; scenario cases: `turnbuckle_cases.py`, `dazed_cases.py`,
  `lockup_cases.py` and `running_cases.py`; references resolve as `exhibition-v2/...`
  (including saved case titles).

## Assumptions and rules

1. **Minimum segment length:** no segment should be shorter than one second (30 frames). This applies
   to setup segments and to test/flow segments. If a proposed setup would be under 30 frames, its
   setup is rolled into the test segment that needs it, or into a larger category segment; do not
   create a tiny setup node.
2. **Running tests contain the run:** there is no `P1 Running` or `Opponent Running` setup node.
   Running strikes, running dodges, running grapples and running-into-ropes/corner all start with
   the run already being performed in the test segment.
3. **Buffer frames:** every segment starts with **4 frames of no new input** before its flow. If the
   parent endpoint holds a button or stick (for example a turnbuckle perch holding A, or a rope hold),
   those frames keep the held input; otherwise they are neutral. The buffer is ordinary segment
   frames, so decomp-dj needs no special field for it. (`[[compare]] preroll` is the separate
   comparison-core setting; it is not the segment-level buffer.)
4. **Feature categories come from the match:** `Apron`, `Floor`, `Weapon` and `Table` are direct match
   categories, not descendants of `Grapple` or another state. Their setup includes the
   movement to the category's starting state.
5. **Actor convention:** P1 is the actor and P2 the opponent unless a flow swaps roles. For an apron
   flow that needs both wrestlers on the apron, P2 steps out inside that flow.
6. **No tiny state hubs:** ring states that would be a few frames under `Grapple` become
   top-level ring categories (or their setup goes inside the test flow). A segment is a setup node
   only if it is itself over one second and has useful children.
7. **Pokes/RNG:** the decisions from the previous review still apply: simple state pokes are fine;
   RNG-state control or one-frame timing is preferred over gameplay-value pokes where practical.

## Tree

```text
Exhibition (P1 vs P2) match root
├─ Neutral             (clean, out of reach; run-direction and running flows)
├─ Grapple             (clean, in reach)
│  ├─ Front Lock-up Weak      (10 front move cases)
│  ├─ Front Lock-up Strong    (10 front move cases)
│  └─ strike / block / evade / counter / running-at-close test flows
├─ Rear                (P1 behind dazed P2, direct setup)
│  ├─ Rear Lock-up            (4 weak rear move cases + hold/carry outcomes)
│  └─ Rear Lock-up Strong     (4 strong rear move cases)
├─ Down                (P2 down, direct setup; running down strike, leapfrog)
├─ Corner              (P2 slumped in corner, direct setup)
│  ├─ Corner Lock-up          (2 front weak cases)
│  ├─ Corner Lock-up Strong   (2 front strong cases)
│  │  └─ Corner Hang
│  └─ corner test flows
├─ Ropes               (P2 at ropes, direct setup)
├─ Turnbuckle          (P1 back to turnbuckle, P2 standing in front; direct setup)
│  ├─ Opponent Standing
│  │  ├─ Climb Back Down
│  │  ├─ Landing Attack (Standing)
│  │  ├─ Missing Attack (Standing)
│  │  ├─ Block/Counter
│  │  ├─ Hold to Stay
│  │  └─ Taunt (from Stay)
│  ├─ Opponent Downed
│  │  ├─ Landing Attack (Downed)
│  │  └─ Missing Attack (Downed, Gets Up)
│  ├─ Opponent Outside
│     ├─ Landing Attack (Outside)
│     └─ Missing Attack (Outside)
│  └─ P2 Special Dive
├─ Dazed               (P2 dazed on feet; escape 240)
│  ├─ Spun
│  ├─ Ends Naturally
│  ├─ P2 Mashes Out
│  ├─ Hit While Dazed (Weak)
│  ├─ Hit While Dazed (Strong)
│  ├─ Counter
│  └─ Pushed                    (user-added; not in dazed_cases.py)
├─ Special             (P1 special ready, direct setup)
├─ Low Health          (P2 low health, direct setup; optional)
├─ Apron                      (P1 on apron, P2 in ring; direct setup)
│  ├─ Side strikes            (P2 steps out to the apron inside the flow)
│  ├─ Around Turnbuckle       (clockwise + counterclockwise, one segment)
│  ├─ Stairs                  (down the corner steps)
│  └─ other apron flows
├─ Floor                      (both outside; direct setup)
│  ├─ Barricade               (setup from the floor, still >1 s)
│  ├─ Ramp flow               (poked position if needed; a flow, not a setup hub)
│  └─ other floor flows
├─ Weapon                     (both outside, P1 grabs a weapon; direct setup)
│  ├─ Light hit
│  ├─ Heavy hit
│  ├─ Downed hit
│  ├─ Throw
│  └─ Block/Catch
└─ Table                      (both heading south; direct setup)
   ├─ On Announce Table
   └─ table flows
```

### What each category is for

| Category | Starting setup | Example child flows |
|---|---|---|
| `Neutral` | Both standing apart mid-ring | Running strike; running dodges; run into ropes; run into wall; stop/turn; corner taunt. Each child includes the run start. |
| `Grapple` | Both standing in reach mid-ring | Weak/strong strikes, block/evade/counter, front lock-up weak/strong, directional lock-up inputs, close running attacks after the run is started |
| `Rear` | P1 behind a dazed P2, back to P1 | Rear strike, counter behind, rear lock-up moves |
| `Down` | P2 down, P1 near. As built (`ring_down`: a front weak A with no direction) P2 is on all fours, `flags80` 0x18 (Down + Sitting, face down), not lying flat; the lying-flat poses need their own setups (face down and face up) | Ground strikes, cover/pin, ground grapple (hold or pin by pose and move), pick-up, hit-while-down flows |
| `Corner` | P2 slumped in a corner, P1 in reach | Corner strikes, pull/set flows, corner lock-up moves, corner hang/yank down |
| `Ropes` | P2 at the ropes, P1 in reach | Rope-position strikes/evasions; rope-related flows |
| `Turnbuckle` | P1 with back to the turnbuckle, P2 a couple feet in front | Bases for opponent standing, downed and outside; climb down, landing/missing attacks, block, stay and taunt |
| `Dazed` | P2 dazed on its feet, P1 in reach; timer poked to 240 | Spin twice, wake naturally, mash out, weak/strong strikes |
| `Special` | P1 SPECIAL full, P2 in reach | Special/finisher flows |
| `Low Health` | P2 low health, P1 in reach | Health/pin-related flows; optional |
| `Apron` | P1 on apron, P2 in ring | Side strikes (P2 steps out); around-turnbuckle CW+CCW; stairs; apron strikes/grapples/entry/exit |
| `Floor` | Both outside on the floor | Floor strikes/grapples; barricade; ramp flow; floor transitions |
| `Weapon` | Both outside, P1 holding a weapon | Light/heavy/downed hit, throw, block/catch |
| `Table` | Both on the floor heading south, just short of the table | On-announce-table flows, throw onto table, table break |

The three specific review examples are handled as follows:

- **Weapon:** `Weapon` is a direct match category. It moves both wrestlers outside and gives P1 a
  weapon; each hit/throw/block/catch is a child flow. It is not nested under apron or floor.
- **Apron:** `Apron` is a direct match category with P1 already on the apron. `Side strikes` moves P2
  out during its own segment. `Around Turnbuckle` is deliberately one segment that takes P1 around
  the outside of the turnbuckle clockwise and counterclockwise (in whichever order is convenient).
  `Stairs` is a separate flow down the corner steps. No `Both on Apron` setup node is needed.
- **Running:** no running-state setup nodes. Every running test starts in `Neutral` and
  includes the run start; running dodges, running strikes and running grapples are child flows under
  `Neutral`/`Grapple` as appropriate.

### Turnbuckle

`Turnbuckle` is now the pre-climb state: P1 stands with its back to the top-left turnbuckle
and P2 stands a couple feet in front. The three base segments are:

- `Opponent Standing` — P1 climbs with P2 still standing.
- `Opponent Downed` — P2's health is poked to 40, P1 slams with A+up, and the base waits until P2 is
  lying **face up** (state 0x31, down flag, `flags8a` FaceDown clear) before climbing.
- `Opponent Outside` — P2 moves to the floor outside the ring and P1 climbs.

The saved scenario cases under those bases are listed in the tree above. `Block/Counter` times P2's R
press for the turnbuckle dive; `Hold to Stay` holds B to keep P1 perched; `Taunt (from Stay)` pushes
the stick while B is held and reaches the turnbuckle taunt state.

**Dive-miss landings.** Both wrestlers use the generic turnbuckle dives: 256 (standing target), 261
(downed target), 263 (standing target on the floor) and 264 (downed target on the floor). P2 also has
257 (the standing finisher dive); neither has 262. Misses with 256, 257 and 263 end on the feet with
no health loss. Misses with the downed-target dives 261 and 264 can put the diver on their back:
if the target recovers during the flight, the diver enters state `0x31` for about 29 frames, takes
no health damage, and gets up afterwards. This was reproduced for P1 and P2 with 261, and for both
with 264. `Missing Attack (Downed, Gets Up)` saves the in-ring 261 case.

**P2 special dive.** `P2 Special Dive` branches directly from `Turnbuckle` rather than adding a
separate P2 hub. P1 walks out of the corner, P2 takes the corner and P1 returns in front (the two swap
places). P2's spirit is poked to 100 with SPECIAL set, then P2 taunts with the stick to enter finisher
mode; P2 climbs and releases the dive as move 257. The case ends with P1 down and hurt (health 224)
and P2 standing.

One review item was not built: a **rolling dodge by a downed opponent**. A turnbuckle dive at a downed
target takes the `DownedTargetDive` path, which calls `dive_land_hit` without `dive_counter`; the R
timed-press path is only evaluated for the non-downed dive. The `RollToRingSide` state is a get-up roll
under `end_flags Out`, not a dive dodge.

### Dazed

`Dazed` now pokes `escape` to **240** instead of 900. At the hub endpoint `escape` is 237.
The escape value counts down while P2 is in state `0x32`; when it goes below zero P2 plays the
wake animation and stands. In decomp-dj frame terms the old 900 gave roughly 1,840 frames
(about 30.7 s); with 240 the natural-end case is **526 frames (about 8.8 s)**. The 900 value was why
`Ends Naturally` at 600 frames never reached the wake.

What Dazed handles specially:

- **Mashing:** A / B / L / R presses count (at least two frames apart); every fourth counted press
  removes one extra tick. At the shortest useful delay that is only about a 5% speed-up:
  `P2 Mashes Out` is 500 frames versus 526 natural. Pushing the stick sets `escape` to zero and
  keeps P2 dazed instead.
- **Spin:** L or C-left within 85 starts the spin pair `0x97 / 0x98`. `Spun` now does two
  verified spin starts.
- **Walk/push:** Dazed is walkable; walking into a dazed opponent pushes both at half speed
  (`PushingDazed`).
- **Hits:** Dazed has its own strike-reaction rows. The saved weak strike knocks P2 into `0x2D`;
  the saved strong strike puts P2 into OffBalance `0x33`. Dazed also shares the timed-R strike
  counter branch with OffBalance/KnockedBack.
- **Counter:** weak/strong standing strikes are not counterable (their attacker states fail
  `strike_counter_check`). The `Counter` case uses P1's running shoulder block (state `0x07`) and
  P2's timed R; it ends with P1 in `0x65` (StrikeCounterDefender) and P2 in `0x64`
  (StrikeCounterAttacker). The case zeroes `g_rand_pool` before the R press because the Daze
  timed-press chance is RNG-driven; P2's counter then goes on into the ground hold (`0x48 / 0x49`)
  and damages P1 by 8.
- **Grapple:** a manual A can still start a lock-up on a dazed opponent; the `grapple_move` helper
  waits for a standing/lock-up opponent, so such a case needs a direct A press.

The user-added `Pushed` segment is left untouched; it is not in `dazed_cases.py` and has no goal yet.

The point of the shorter timer is not to remove those tests; 240 still leaves room for two spins,
the hit cases, and the mash case. The constant is `DAZED_ESCAPE` in `newtree_v2.py` if a different
length is wanted.

### Lock-ups

`lockup_cases.py` now covers the lock-up move table. The cases press one input from an existing
lock-up hub and let it settle:

- **Front:** 20 cases, A/B × none / left / right / up / down, weak and strong.
- **Rear:** 8 cases, A/B × none / direction, weak and strong.
- **Corner:** 4 cases, front A/B, weak and strong.
- **Controls:** `Switch (Weak)`, `Switch (Strong)`, `Release`, `Whip (Weak)`, plus the rear hold
  and carry outcomes.

The rear list has four cases: `Rear Hold (P2 Escapes)` and `Rear Carry (Fails)` keep the observed
immediate escape/failed lift, while `Rear Hold (Held)` and `Rear Carry (Succeeds)` use a P2 health
poke (health 31) a few frames before the attempt to make the hold and carry succeed. The hold and
carry success cases end while the move is active.

`Rear Lock-up Strong` and `Corner Lock-up Strong` are setup children added for the strong input
tables. The cases check `P1.move_num`; the strong front/rear and corner moves that chain into a
hold or pin accept either the table move number or the chained move number (`296/297/299`,
`301/302`, `304/306/308`). They settle in the hold or pin rather than forcing the move to end.

The saved move cases now continue until P1 is standing and P2 is in a stable downed/dazed/standing
state. They then run a 30-frame (one-second) tail and check that both are still stable. The four
corner move cases were already extended in the editor and were left as they were.

The corner table's rear inputs are not covered yet; the current corner hubs are front lock-ups.

### Running and rope rebound

`running_cases.py` has 16 cases under `Neutral` and `Down`:

- nine `Run Direction` cases (none, four sides and four diagonals), each starting the run inside
  the segment;
- `Rope Rebound`, which runs into the ropes and waits for the relaunch;
- `Running Strike` (B shoulder block), `Running Grapple` (A), `Running Dodge` (L);
- `Running Down Strike`, `Leapfrog (Downed)` and `Two Runners`.

The running attacks walk P1 back to `-150` before starting the run so the input window is reachable.
The settled-direction, rope-rebound, dodge, strike, grapple, down-strike, leapfrog and two-runner
cases now wait for both wrestlers to reach a stable standing/downed/dazed state, run a 30-frame
tail, and check stability again. `Run Direction (UP)` and `Run Direction (DOWN)` still stop at the
rope rebound because the self-run continues alongside the ropes.

Still missing from this pass:

- `run.into-corner`, `run.stop-turn` and `run.rebound-input` need a **whipped** runner
  (`flags86 0x800`); a self-run arrives in `Running`/`RunIntoCorner` differently. The self-run
  `Rope Rebound` is covered, but the A/B/L/R rebound response in `state_04` also requires the
  whipped-runner flag and the `attrs +0x34` bit, so it is not.
- `run.into-wall` needs the floor/barricade area rather than `Neutral`.
- `run.target-move` and the self-run corner taunt are not covered yet.

## Setup nodes that remain below a category

Only nodes that are themselves over one second and useful to several flows are kept:

- `Front Lock-up Weak` / `Front Lock-up Strong` under `Grapple`
- `Rear Lock-up` / `Rear Lock-up Strong` under `Rear`
- `Corner Lock-up` / `Corner Lock-up Strong` under `Corner`
  - `Corner Hang` under `Corner Lock-up`
- `Opponent Standing`, `Opponent Downed` and `Opponent Outside` under `Turnbuckle`
- `On Announce Table` under `Table`
- `Barricade` under `Floor` (a feature with more than one barricade flow)

All of these are already comfortably over 30 frames. If any added flow would be shorter, it includes
its own approach/setup instead of getting a new parent node.

## Flows that need adding to the manifest

The current interaction manifest does not yet contain the full apron traversal flows. Before adding
those flows to the v2 tree, add:

- **Apron corner walk:** the `ApronCornerWalk` (0x02) flow, clockwise and counterclockwise around the
  outside of a turnbuckle; the segment can run both directions in sequence.
- **Apron stairs:** the `DropDown` (0x6E) corner-steps variant (runs down the steps), as its own
  segment.

The running-start variants are not new interaction rows; they are existing running interactions
whose tree-level segments will include the run start.

## Relationship to the current v1 tree

The v1 root segment has been removed, though its remaining child segments stay on disk. V2 is
built under its own root rather than replacing it. The main changes relative to v1 are:

- `Apron`, `Floor`, `Weapon` and `Table` become direct match categories.
- The tiny state hubs (`Behind Opponent`, `Opponent Dazed`, `Special Ready`, `Low Health`,
  `P1 Running`, `Opponent Running`, `On Ramp`, `At Ring Steps`) are removed as setup nodes.
- The orientation state nodes (`Opponent on Apron`, `P1 on Apron`, `Both on Apron`,
  `Apron over Floor`, `Opponent on Floor`, `P1 on Floor`, `P1 on Floor, P2 on Apron`) are replaced
  by category flows that move the other player when needed.
- `Holding Weapon` / `Opponent Holding Weapon` become the single `Weapon` category plus role-flows.
- Running tests include their own run start.
- Every segment gets a 4-frame buffer at its start.
