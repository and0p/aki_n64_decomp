# No Mercy exhibition setup tree v2 (category-first)

This is the category-first setup tree built under its own `Exhibition v2 (P1 vs P2)` root. The old
`Default Rules` and v1 `Exhibition (P1 vs P2)` root segments were removed after backing up the
replay tree; their remaining child segments are still on disk. The interaction inventory is in
[`interactions.md`](interactions.md).

## Implementation status

- Root: `Exhibition v2 (P1 vs P2)`, id `403dace5-0154-4712-a1c0-e1f9be12cdbc`, 2124 frames,
  tagged `match cfg-exhibition-v2`; a TAS root from power-on, not a snapshot root.
- The tree below it is checked by `audit.py` (every segment against the rules; `--play` replays them all).
- The old `Default Rules` and v1 `Exhibition (P1 vs P2)` trees have been removed; this is the
  only match root.
- Builder: `newtree_v2.py`; scenario cases: the `*_cases.py` files; references resolve as `exhibition-v2/...`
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
5. **Actor convention:** P1 is the actor and P2 the opponent unless a flow swaps roles. Setups put P1
   in the actor's place, but a case may let P2 act: if P2 already stands where the action starts, P2 does it, and
   the two do not walk around each other to swap places (`Rope Push (From Ring)`). For an apron
   flow that needs both wrestlers on the apron, P2 steps out inside that flow.
6. **No tiny state hubs:** ring states that would be a few frames under `Grapple` become
   top-level ring categories (or their setup goes inside the test flow). A segment is a setup node
   only if it is itself over one second and has useful children.
7. **Everyone moves at once:** when both wrestlers have somewhere to go, they walk at the same time
   (`bot.run_together(p1.go_to(...), p2.go_to(...))`). One waits only when it would bump into the other
   or needs what the other is doing, and then only as long as that takes.
8. **Settled endings:** a segment without children runs until everyone rests (standing, down, dazed,
   perched, on a ladder) for 30 frames, or 30 frames past the end of the match. A setup that others start
   from may end mid-hold. No segment stops on the frame its action begins: the action's code would not run.
9. **No accidental run-ins:** a health of 0 sends the loser's ally into the ring. Setups that only need P2
   to stay down poke its health to 40; `Low Health` (5) is the one that leads to a run-in, on purpose.
10. **A child belongs under the situation it needs**, and under the shortest one that has it: the tag
    partner's save starts from `Partner Pinned`, not after a tag and a walk back to the apron.
11. **Pokes/RNG:** the decisions from the previous review still apply: simple state pokes are fine;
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
│  ├─ Ramp                    (side by side at the way backstage)
│  │  └─ Entrance Stage       (area 10; dragged in)
│  │     └─ Hallway           (area 20; dragged in)
│  │        ├─ Bar            (area 21; pool table)
│  │        ├─ Parking Garage (area 22; a car to climb)
│  │        │  └─ On Car      (both up on it)
│  │        ├─ Boiler Room    (area 23)
│  │        └─ Locker Room    (area 24; breakable table, two boxes)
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
| `Down` | P2 down, P1 near. As built (`ring_down`: a front weak A with no direction) P2 is on all fours, `action_flags` 0x18 (Down + Sitting, face down), not lying flat; the lying-flat poses need their own setups (face down and face up) | Ground strikes, cover/pin, ground grapple (hold or pin by pose and move), pick-up, hit-while-down flows |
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
  lying **face up** (state 0x31, down flag, `pose_flags` FaceDown clear) before climbing.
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

The corner table's rear inputs (130 / 132 / 134 / 136) are in `singles_cases.py`: from `Corner`, P2's slump is
poked to its face-down form (slumped facing the turnbuckle) and each case makes its own lock-up.

### Running and rope rebound

`running_cases.py` has 16 cases under `Neutral` and `Down`:

- nine `Run Direction` cases (none, four sides and four diagonals), each starting the run inside
  the segment;
- `Rope Rebound`, under `Ropes`: P1 runs from P2 across the ring, rebounds and stops;
- `Running Strike` (B shoulder block), `Running Grapple` (A), `Running Dodge` (L);
- `Running Down Strike`, `Leapfrog (Downed)` and `Two Runners`.

The running attacks walk P1 back to `-150` before starting the run so the input window is reachable.
The settled-direction, rope-rebound, dodge, strike, grapple, down-strike, leapfrog and two-runner
cases now wait for both wrestlers to reach a stable standing/downed/dazed state, run a 30-frame
tail, and check stability again. `Run Direction (UP)` and `Run Direction (DOWN)` would run from rope to
rope for ever, so P1 presses the D-pad after the first rebound, which stops the run.

Still missing from this pass:

- `run.into-corner`, `run.stop-turn` and `run.rebound-input` need a **whipped** runner
  (`run_flags 0x800`); a self-run arrives in `Running`/`RunIntoWall` differently. The self-run
  `Rope Rebound` is covered, but the A/B/L/R rebound response in `state_04` also requires the
  whipped-runner flag and the `attrs +0x34` bit, so it is not.
- `run.target-move` is covered from `Floor` (`Running Dive Out Of Ring`, moves 265 and 266).
- `run.into-wall` as generic move 92 needs a full-height wall, which ringside does not have: it is a
  backstage case (`Whip Into Hallway Wall`). Being whipped into the barricade or the ring's side is `Whip Into Barricade` and its kin.

### The rest of the one-on-one interactions

`singles_cases.py` holds 64 cases for the manifest rows nothing covered before, under the hubs that already
existed (no new hubs):

| Hub | Cases |
|---|---|
| `Neutral` | taunts, P2's dive off the corner at a downed P1 |
| `Grapple` | directional strikes, the A+B lunge, a strong strike countered, a grapple deflected with L, both grappling at once |
| `Rear` | strike from behind, a running strike dodged from behind |
| `Front Lock-up Weak` / `Strong`, `Rear Lock-up`, `Apron Lock-up` | walking and turning, front / rear / apron reversals, the whip reversed, the strong whip into the corner |
| `Ropes` | thrown over, knocked over, knocked into (draped), pin broken by the ropes |
| `Irish Whip` | the finisher grab at the returning runner (move 94) |
| `Kneeling`, `Prone`, `Supine` | get-up strike / grapple / roll, running leap, drag, pin let go, submission, the ground grapple from the other end |
| `Corner` | running grapple and strike, the four rear lock-up moves |
| `Opponent Standing` (perch) | P1 grabbed off the turnbuckle |
| `Apron` | dodge, knocked off, strike along the apron, down the steps, climbing the turnbuckle |
| `Floor` | barricade and ring-post whips, put back into the ring, grapples at the apron and the ring, the ring steps climbed (as a weapon they have their own setup, below), strike / jump / running dive off the apron, the taunt and dives from the ring at one outside |
| `Barricade` | slammed into it, knocked into it, whipped from it into the ring's side |
| `Table`, `P1 on Table` | run onto it, put onto it, dive off it |
| `Weapon` | picked up again, a thrown weapon stopped with R, the holder grappled; swapped at the barrier for a signature weapon (`weapon_cases.py`) |

What these showed about the timing and the setups:

- A timed R counter has to start within 3 frames of the hit; earlier it is an ordinary block.
- A wrestler who walks away still faces the opponent, so "from behind" needs a dazed one (`Rear`).
- Knocked back at the ropes, a wrestler goes over them when he meets them in the first 5 frames of the
  stagger, and is draped over them (0x17) when he meets them a little later: he has to start about 80 off.
- Two grapples clash only when the second is in the first 3 frames of its reach as the first arrives.
- `Kneeling` holds P2 down with a long escape count, so the get-up cases poke it to 30.

Still to do: an opponent dodging a dive in mid-air, the specials across the ropes 147 / 151 and the rear corner
finisher 138.

### Moves and traits written into RAM

`move_cases.py`, `dive_cases.py` and `trait_cases.py` cover what this pair cannot do by themselves. Instead of
picking other wrestlers, each case writes the move (`moveset.give`) or the trait (`moveset.traits`, `specials`)
into the match's own copy of the wrestler's data, so all of them hang under the hubs that already existed.

| Hub | Cases |
|---|---|
| `Front Lock-up Strong`, `Rear Lock-up` | carried to the ropes and the corner (forward, backward, finisher), a carry reversed, moves repeated without letting go, reversals into a rear move, an opponent too heavy to lift |
| `Neutral` | springboard and slingshot moves, the running flying move, jumping up the corner and climbing it facing out |
| `Opponent Downed` | the special dive, a dive into a pin |
| `Apron` | the ways in by trait: jump in, over the top, leap in, flip in, and through the ropes |
| `Floor` | the springboard at one outside, straight in over the top, up to the apron at a run, the unique move (287) the game does outside the ring in place of a carry |
| `Irish Whip` | L at a runner: leaping over him with the leap trait; without any of the traits L is only the grapple evade (0x6B) |
| `Tag` | the partner's dives at a carried man, from the apron and the turnbuckle |

- A move is an animation, a record id and a record; the reversals are the next moves, two animations apart.
- A held A at the corner only climbs; letting go at the top starts the dive.

### The ring steps, and weapons in and out of the ring

`steps_cases.py`: `Floor` → `Ring Steps In Hand` (setup) → swung, thrown, run with, taken away, used on a downed
man, taken into the ring, and put into the ring and taken back out. The last is the only pick-up over the edge
(0x91): the hand passes 10 or so above the mat, too high for a flat weapon lying there, but the steps are tall
enough. The two dives off the top of the ladder (0xB8) are under `P1 On Ladder Rung`.

### Backstage

`backstage_cases.py` holds the way backstage and what each area offers. `Ramp`, `Entrance Stage`, `Hallway` and
the four rooms are setups: each is the drag into that area, so the transition and the setup are one segment.

| Setup | Cases |
|---|---|
| `Ramp` | whipped through the entrance |
| `Entrance Stage` | back to ringside by drag and by whip, a weapon, whipped and knocked to the stage's edge |
| `Hallway` | back to the stage, whipped into the locker room (the nearest door), whipped and knocked into the wall |
| `Bar` | onto the pool table (climbed, run onto, put on), dive off it, slammed through it, a weapon from the bar |
| `Parking Garage` | put onto the car, run onto it |
| `On Car` | a slam on it, knocked off, shoved off and then a dive onto the opponent below (`Shoved Off Car` → `Dive Off Car`) |
| `Boiler Room` | whipped into the pipes, whipped back to the hallway |
| `Locker Room` | put onto the table, followed up and slammed through it (one segment), a box lifted and swung, a weapon from the lockers |

How to get through a door (a wall with flag 0x200):

- **Drag** (0xD0 / 0xD1): lock up side by side within about 60 of the door, then C-down with the d-pad toward it.
- **Whip:** P1 between P2 and the door, about 170 from it, then C-down. A whip always goes behind or beside the
  whipper; a direction the whipper faces is replaced by the one behind it.
- **Far doors:** the bar and the garage are at the other end of the hallway, so both wrestlers run there side by
  side (`dash`: C-down and a direction, then the opposite direction 150 short to stop). It saves about 220 frames
  over walking; use it for any long straight way.
- Walking into a door, or running into it unwhipped, does nothing. There is no count-out backstage.

Not covered: the stages of the other rings (areas 11-19; only the scenery and the wall positions differ), and
the drag and whip through every remaining door, which run the same code.

### Moves with an effect sprite

`effect_cases.py`: the fireball (animation 14205, object type 31) and the mist (14217, and 15610 in the corner,
type 32). Only a created wrestler can be given them, so each case writes the move's animation code and record id
over one of The Rock's moves; damage and flags stay those of his own move. The fourth such animation, 13559, is
a counter that no wrestler's counter set ever picks.

## Tag and ladder trees

```text
Exhibition Tag 1v2v3v4
└─ Tag                               P1 and P3 legal, P2 and P4 on their aprons
   ├─ Both Partners Return From Floor      P2 and P4 drop to the floor; the game walks them back
   ├─ Partner Pinned (setup)               P3 is pinning P1
   │  ├─ Apron Partner Saves               P2 comes in and breaks the pin (state 0x29)
   │  └─ Illegal Man Stays While Partner Held   P2 may stay until P1 kicks out, then is sent back
   └─ Tag In                               P2 legal, P1 still in the ring
      ├─ Double Team (setup)
      │  └─ Double Team Grapple
      ├─ Partner Tags In From Corner
      └─ Illegal Man Return
         └─ Tag Back In
```

`setup_cases.py` builds `Partner Pinned`, `Double Team` and the ladder setups; `tag_cases.py` and
`ladder_cases.py` hold what is below them. An earlier proposal put all of these directly under `Tag` or
`Tag In`. Taken from it: the save and the floor return need no tag first. Not taken: `Tag Back In` straight
under `Tag` (there is nobody to tag back before a first tag).

`Illegal Man Stays` used to start after a tag with P2 and P3 moved and put into the pin by pokes. Played for
real from there it does not work: P1 is sent back to the apron before P3 can slam and cover P2.

The 3-way ladder whip only works with P1 and P2 on the line that runs into the ladder; off it, P2 hits the
climber instead and the climber falls whatever the RNG pool says.

`tag_cases.py` also has the partner reaching for the tag and balancing on the corner.

## Endings and Rumble trees

`endings_cases.py` and `rumble_cases.py`, each match set up through its own menus segment:

```text
Exhibition TKO & Count-Out P1vsP2
├─ Beats The Count / Counted Out / Both Counted Out / Time Limit Draw
├─ TKO In The Corner / TKO Outside Does Not Count
└─ In Reach (Nearly Beaten) (setup)
   └─ TKO From Finisher / TKO From A Strike / Gets Up From TKO Stagger
Ironman P1vsP2
├─ Count-Out Scores A Fall / Disqualification Scores A Fall / Time Runs Out Level
└─ In Reach (Ironman) (setup)
   ├─ TKO Scores A Fall
   └─ Pin Scores A Fall
      └─ Time Runs Out With A Lead
Royal Rumble P1vP2vP3vP4
├─ Pinned (Next Entrant) / Thrown Over The Top (Next Entrant)
└─ Two Thrown Out At Once
   └─ Last One Standing
```

- A disqualification only counts in the ring.
- The Rumble allows no whip or shove over the ropes: a strong strike at the ropes is what puts a man out.

## Triple threat, handicap and falls count anywhere

`matchtype_cases.py`, each match set up through its own menus segment, every wrestler on a pad:

```text
Exhibition Triple Threat P1vsP2vsP3
├─ In Reach (Triple Threat) (setup)
│  ├─ Third Man Breaks Up Pin / Pin Wins
│  └─ Carrier Struck As The Lift Ends, Carried Man Hangs In The Air (BUG)
├─ One Counted Out And Kept Out, Play Goes On / Two Counted Out, Last One Wins / All Three Counted Out
└─ Rope Push Away From Third Man / Rope Push Into Third Man
Exhibition Handicap P1&P2vsP3
├─ In Reach (Handicap) (setup)
│  └─ Team Pins Lone Man / Lone Man Pins One Of The Team
├─ Both Grab A Runner
└─ One Partner Out, Lone Man Wins / One From Each Side Counted Out / Lone Man Counted Out
Exhibition Falls Count Anywhere P1vsP2
└─ On The Floor (Falls Count Anywhere) (setup)
   └─ Pin On The Floor / Submission On The Floor
```

- In the triple threat P1 faces P2, P2 faces P3 and P3 faces P1, so P1's lock-up on P2 is a rear one until P2
  turns to P1 with C-right.
- `Both Grab A Runner` needs both A presses on the same tick, with both partners facing the runner.
- A third man's ordinary strike goes through a man in a lock-up; only his break-up strike on a pin or hold lands.
- `Carrier Struck As The Lift Ends, Carried Man Hangs In The Air` shows a bug of the game itself, and has the tag `BUG`.
  P3 presses strike 62 or 63 ticks after the carry starts, so that it lands on the one tick (the 75th) between the lift's
  end and P1 being marked as holding. The write to P2's health is only so that the lift works.
- Left out as repeats (no new code, no new outcome): a pin backstage, a strike that hits one's own partner. The
  handicap match's run-in is CPU-controlled and Survival is played against the CPU: both wait for the CPU matches.

## Leftover branches

`branch_cases.py` adds 25 segments under the hubs above for branches of the move code nothing else ran. A move is only
there when the game picks it by itself (where the two stand, finisher mode, what the other is doing), not because it
is in some wrestler's move list.

| Under | Segments |
|---|---|
| `Apron` | the finisher and the strong move across the ropes, from each side; walking along the ropes in a lock-up; running grapple at the apron; grapple that misses; dive at one on the apron; run along the apron up the turnbuckle; runner off the ropes knocks a man off the apron |
| `Corner` | finisher from behind, running grapple from behind |
| `Front Lock-up Strong` | move that ends in a strike; rolling move a super heavy turns around; whip reversed into a corner strike that hits |
| `Neutral` | dive dodged on the ground; run started with the back to near ropes; running flying move that hits; two runners collide on the apron; grappled and struck while taunting |
| `Opponent Standing` | dive hits a taunting man from behind |
| `Floor` | dive at a downed man outside |
| `Tag` | the finisher with the partner (A+B+L+R) |
| `In Reach (Triple Threat)` | dive breaks up a pin; whipped into a man in the corner |

- A dive is dodged when the downed man's time runs out while the diver is in the air (0x79-0x7B, steps 2-3): his
  escape time is set to 16 as the diver leaves the turnbuckle.
- Not reached: a dive at a downed man that hits a third man standing in between. The code allows it, but the diver missed
  him from every spot tried.
- Left out: the finishers' "from behind" and "in the corner" variants with the partner (one instruction each), and a
  dive off the ladder at a downed man (the same path as `Dive Off Top Of Ladder`).

## Cage tree

`cage_cases.py`, under `Cage Match P1vsP2` (tag `cfg-cage-v1`, references `cage-v1/...`):

```text
Cage Match P1vsP2
├─ Cage In Ring        whip into the cage, reversed; slammed into the wall behind, reversed; running climb,
│                      running shake
├─ On Cage Wall        P1 on the wall, P2 below
│  ├─ (from above)     strike down, strikes to either side, strike caught; dive, dive that misses
│  ├─ (from below)     yanked off, struck, shaken at while high, running jump
│  ├─ (both)           two on the same wall
│  ├─ Top Of Cage      escape, back down, grip lost at the top
│  └─ Hanging Off Cage pulls back up, shaken off, struck
├─ Both Climb And Move Along (near and far walls)
└─ Both Climb In Finisher Mode (side walls; climbs down into the ring at the end)
```

- Hold the d-pad against the ropes or the wall for a few ticks before C-up, C-right or B: they are only read at a
  wall the wrestler touches.
- `Top Of Cage` and `Hanging Off Cage` end mid-action, since spirit runs down there: their cases start at once.
- Not reached: the runner who hops over a dropped opponent into the cage wall (a whipped runner stops before it
  gets back to the far ropes). The CPU's cage decisions belong with the CPU matches.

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

## Relationship to the current v1 tree

The v1 root segment has been removed, though its remaining child segments stay on disk. V2 is
built under its own root rather than replacing it. The main changes relative to v1 are:

- `Apron`, `Floor`, `Weapon` and `Table` become direct match categories.
- The tiny state hubs (`Behind Opponent`, `Opponent Dazed`, `Special Ready`, `Low Health`,
  `P1 Running`, `Opponent Running`, `On Ramp`, `At Ring Steps`) are removed as setup nodes. (`Ramp` came back on 2026-12-26 with backstage below it.)
- The orientation state nodes (`Opponent on Apron`, `P1 on Apron`, `Both on Apron`,
  `Apron over Floor`, `Opponent on Floor`, `P1 on Floor`, `P1 on Floor, P2 on Apron`) are replaced
  by category flows that move the other player when needed.
- `Holding Weapon` / `Opponent Holding Weapon` become the single `Weapon` category plus role-flows.
- Running tests include their own run start.
- Every segment gets a 4-frame buffer at its start.

## CPU hub (in a scratch project; not installed)

CPU tests get their own hub, `CPU`, directly below the loaded match (`Exhibition P1vsP2`), beside the hubs of the
input-driven tests. Nothing input-driven goes below it and no CPU case goes elsewhere. Another match type gets its own
`CPU` hub below its own loaded match.

```text
Exhibition P1vsP2
├─ Neutral, Grapple, ...     (input-driven)
└─ CPU                       (the CPU-toggle unlock is written; both still stand)
   ├─ Neutral (CPU), Grapple (CPU), Dazed (CPU), Rear (CPU), Kneeling (CPU)
   └─ Prone (CPU), Supine (CPU), Corner (CPU), Ropes (CPU)
      └─ cases: the CPU is switched on in the case itself, so the setup plays the same every time
```

- **Sweep cases are generated and stay local** (`_local/ai_sweep/`: `gen.py`, `run.sh`, `cov.py`, `mut.py`). They are
  checked against the C++ and thrown away. Only cases worth watching are meant for the live tree.
- **A case is RAM writes**: health, spirit, meter, CPU level and skill, the ten traits, and the match generator. The
  human side, if there is one, plays random inputs. A forced-mode case also writes the AI block's mode and zeroes its steps.
- **Pinning the rolls:** with increment = s - s x 0x5D588B65 (mod 2^32) the generator's state s never changes, so every
  draw is (s & 0xFFFFF) / 1000. Write state, increment and the 32 pool entries (`0x80159350`) together.
- **Use rolls at the thresholds** (`EDGES=1`): a planted off-by-one in `ai_pick_mode_weighted` was missed by 8 random
  cases and caught by 12 threshold cases.
- **Pilot, 2026-12-27** (one on one, in the ring): 305 cases, 36,600 ticks, no difference in match memory or the AI's own
  data. 41.8% of the lines and 34.0% of the branches of `nm_ai.cpp` ran.
- **Not covered:** apron, floor, cage, ladder, backstage, tag and run-in decisions; `ai_state_init` and the move lists
  (they run while the match loads); modes 2, 37, 52, 54, 62, 63, 69, 70, 88-90, 95, 110 and 141 among those that could run
  in the ring or start there.
