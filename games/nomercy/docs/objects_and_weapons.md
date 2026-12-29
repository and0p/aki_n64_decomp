# No Mercy: objects, weapons, ladders and tables

Read from the code (2026-11-01 / 02) with RAM checks (a thrown stop sign, a crowd weapon in hand, the
ring steps). Names in `symbols/nomercy/`; the record is `struct Object` in `types.h`.

## The object records

`g_objects` (0x8016AE10), 180 bytes each (`struct Object`); records 4 and 5 are the two ring steps,
in a ladder match record 3 is the prize and record 6 the ladder, the others are given out as weapons are taken.

| Offset | Field |
|--------|-------|
| +0x00 | type: the weapon type (crowd types from `g_crowd_weapon_types`; 17 the stop sign); −1 unused |
| +0x04 | type2: the object's current form (25 a standing ladder) |
| +0x08 / +0x0C | holder (−1 loose) / owner (who last held or threw it) |
| +0x10 | last hit (slot, or 100 + object) |
| +0x14 / +0x18 | ladder climbers on sides 0 / 1 (−1 free) |
| +0x20 | flags: 0 once picked up; 0x01 / 0x02 the object a move throws, 0x04 loose, 0x08 flying, 0x80 can hit while flying, 0x100 a standing ladder, 0x400 landed, 0x800 landing, 0x4000 falling, 0x10 dropped (also a thrown one that hit another object, or a toppled ladder), 0x20 tossed aside |
| +0x1C | `state_frames`: frames since a ladder was set up, or that a landed object has been spinning down |
| +0x24 | `shake_frames`; +0x28 `base`, the spot it shakes or topples about; +0x34 the angles then (never read) |
| +0x44 | position; +0x50 / +0x54 / +0x58 `tilt_z`, `tilt_x`, `roll`, +0x5C yaw, +0x60 velocity, +0x6C `spin` (a toppling ladder's), +0x78 `yaw_spin`, +0x7C `accel` (the velocity's change a frame), +0x88 / +0x94 the spins' changes, +0x98 / +0xA0 forward and up speed of the object a move throws, +0x9C / +0xA4 their change; +0xA8 where it came loose (`object_fly` tests walls from it while flags 0x30) |

Per-object physics are 140-byte records at 0x800A9C70, filled at run time by code in the main segment
(0x80023950: flags, -1 links), not loaded from a file.

## Each frame (`objects_update`, 0x80140A84)

- **Flying** (flags 0x08): `object_hit_check` while it can hit (0x80, not 0x400), then `object_fly`:
  position += velocity, velocity += the second vector (+0x7C, its change), yaw += spin, spin += its change; below a
  speed of **1.5** the horizontal velocity is zeroed (it comes to rest). Bounces keep a third of the speed.
- **Landed** (0x400): frees its ladder sides; a ladder that is not standing folds its legs (`ladder_hinge_start`).
- Below **y = −20** an object is cleared.
- **Thrown by a move** (0x03, `object_spawn_for_move`): moves along its yaw by +0x98 and up by +0xA0; these change
  by +0x9C / +0xA4 a frame and are kept to at least 1.0.
- `object_set_motion` starts a throw, a drop or a knock (how 0-5 and more), e.g. a charged run into an
  object (`run_collide`).
- `object_hit_check`: a hit test from the owner's record (`strike_hit_test` kind 24); on a wrestler it
  starts the hit with generic move **5 × type + 111** (from 0x800A6040); on another object it knocks that
  one away with a random spin.

## Throwing, dropping and landing (read 2026-11-02)

`weapon_release(w, how)` leaves the object where the hand has it, stores the wrestler's body centre (+0x120; in the
ring set to ±200 when 225 or more out) at +0xA8 for `object_fly`'s wall test, sets it flying (flags 0x08) and gives it a
start:

| how | Used for | Start | Spin |
|-----|----------|-------|------|
| 0 | knocked out of the hand, dropped | flags 0x10; straight up **16-22** | (rand 0-9 − 5) × 11.4 a frame |
| 1 | let go to the side | flags 0x20; **3.0** sideways (facing + 910), **5.25** down | — |
| 2 | put down | flags 0x440 (landed); 10 down; a standing ladder tilts to −1024, others lie flat | — |
| 3 | **thrown** | flags 0x80 (can hit); **30.0** along the thrower's facing, **5.0** up; from the floor at an opponent in the ring a lob instead: × 0.65 forward and 17-21 up | (rand 0-19 − 10) × 11.4 |
| 4 | removed: a weapon still held near the end of 0x8A's grab | the object record is cleared | — |

Starts 0, 1 and 3 use **gravity −1.75** a frame (+0x80); 2 has none. Only the throw (3) has an air drag, of
velocity × −1/75 (+0x7C / +0x84).

`object_fly` moves it and tests a few probe points from its 140-byte record (0x800A9C70 + 140 × object:
+1 the number of points, 2 / 4 / 8 by type from 0x800528F0, +0x2C the points, 12 bytes each, from the
object's model) against the area's surfaces (0x80147BB4-
0x80147C24 by `arena_area_lookup`). **The first landing** keeps a third of the horizontal speed and
bounces up at |vertical| / 5 (/ 10 for a ladder), flags 0x400, a sound; **the second** sets 10 down and
flags 0x800 (settled). Below a speed of 1.5 the horizontal motion stops (`objects_update`).

**Across an area change** (compared with the running game, 2026-12-26: all 12 recorded changes, plus two made for the
test with a weapon in hand and with one in the air): `objects_probe_points` at the top of `match_tick` gives exactly
the points and origins `objects_draw` left, on every tick. `match_tick` runs twice with one draw before the pair: once
inside `match_load(1)`, with the old area's objects still posed, and once from `match_frame` after `match_setup`, when
the new area's objects have their types but every model record's +3 is -1, so there is nothing to compute. They are
posed in that second tick and drawn after it. Objects do not come along: a held weapon is gone in the new area.

**With or without the draw.** `objects_draw` counts a move's effect sprite (types 31 / 32) down and ends it. A build
without `objects_draw` gets that and the points from `objects_probe_points` at the top of `match_tick`; the first
`objects_draw` sets `g_host_has_draw` (`nm_host.h`, ours, not the game's) and `match_tick` then leaves it out. Neither
runs in a match that is not shown (`match_type::Headless`), as in the original; no recording covers that. The countdown
builds a display list, so it needs `virt_to_phys` from the host.

## Getting a weapon

- **C-left with the d-pad toward a zone that allows it** (`input_weapon_grab`; when running, C-left
  alone): zone ids 46-53 are the **ring steps** at two opposite corners, 188-195 two boxes in backstage area 24 (state
  0x8C, held_obj 4 or 5); otherwise the **crowd** hands one over: zone_info is saved in grab_zone_info and state 0x8A
  starts.
- `weapon_pick_type` (for 0x8A, 0x8C, 0x91, 0xBD): attrs +9 (`signature_weapon`), when set, gives the wrestler's
  signature weapon on a chance_check(800); four wrestlers have one: Cactus Jack type 3
  (barbed wire), Big Boss Man 2, Al Snow 8, Steve Blackman 5 (a long stick). Attrs +8 would force one, but no caller asks for it; otherwise a random entry of
  `g_crowd_weapon_types` (0-5, 7-17, 20-24) that
  `weapon_type_allowed` keeps (12 lockable types, mask 0x8009FDEA, probably the unlocks); 14 and 22 are
  left out in ladder matches (g_match_type 0x100000). The crowd weapon chance uses
  `chance_roll` kind 9 (by attrs +6, the weapon trait).
- **Picking up a loose weapon:** 0x8C (12379 picking it up, 12384 failing and looking surprised), also the ring
  steps; for a set-up ladder 12962 (lifting something big at waist height) and 12964 (grabbing at it and missing).
- **Over an edge** (C-left with the d-pad toward the ring from the floor): 0x8E puts the held object in (12461),
  0x91 (11901) takes one out if `object_at_point` finds it at the hand. The hand is about 12 above the mat and the
  test reaches 10 below it, so a flat weapon there was missed; the ring steps, being tall, were taken.
- Holding one: weapon_flags 0x01, held_obj (+0x3C). Dropping it 0x8B (12390, L, R or A); hit while holding a
  big weapon 0x90 (12458 / 12459, throwing while jumping 12460).

## Using it

- A tap of B with a weapon: 0x26 (`state_26_weapon_swing`); a hold: 0x27 (swinging the steps in RAM:
  the opponent went down 0x2D). Generic moves 107-111 are the weapon attacks (+5 × the object's type2).
- At a downed opponent: 0x28 (generic move 110), or 0x62 from the run (generic move 104); the opponent
  goes 0x31 → 0x63.
- Carrying a ladder (object kind 3) to a zone that allows it (`input_weapon_grab_zone`): **0x8D stands it
  up** (12965, then flags 0x100 and a wobble, 12966), or at zones with bit 0x10 (a ring side from the floor)
  **0x8E** puts it into the ring. Any other held object there also gets 0x8E. Throwing a weapon is **0x8F** (`state_8F_weapon_throw`, from `input_weapon_use`): animation 12515 +
  the object's kind, released at **frame 14** with `weapon_release(w, 3)`.
- **Weapon hits are unblockable** (strike_flags 0x600 within 0x100600); a timed R block against a swing
  gives the weapon counter 0x66 / 0x67 (`strikes.md`).
- **DQs:** `strike_dq_check` (from `strike_land`, and from 0x28 at a downed opponent) for a weapon hit by a legal
  man in the ring on another who is not its partner, when weapons are illegal (g_match_rules 0x2000). In a
  guest-referee match it only marks the two, and the guest referee calls the DQ with C-left (`input_c_left_held`).
- `weapon_release` lets go: a loose object at the hand. Grapples make the
  defender drop its weapon; a defender swinging a weapon (0x1B) loses 10 spirit when grappled.
- Weapons stay where they land (the guide's "weapons persist").

## Ladders

- A ladder is an object with type2 **25** (flags 0x100 standing, 0x4000 falling; `ladder_object_update`).
- **C-up** in the ring or on the floor while touching a standing ladder and facing it
  (`input_ladder_climb`): takes a free side (climber0 / climber1), sets held_obj and ladder_side, state
  **0xAA** (location 0x08).
- States 0xAA-0xBD: 0xAA start (12967), 0xAB get down (12968), 0xAC / 0xAD a step up / down (12969 /
  12970), 0xAE idle (12971, 12989 near the top), 0xAF / 0xB0 reaching / leaving the top (location 0x10;
  12987 / 12988), 0xB8 the very top (12996), 0xB7 / 0xBA / 0xBB punching, shoving and yanking across the
  top, 0xB9 a strike from a rung, 0xB4 / 0xB5 pulling a climber off and being pulled off (12982 / 12983, 12984),
  0xB6 jumping off (12972-12974), 0xB2 hit on the ladder, holding on (12978, 12995 at the top) or falling in 0xB3
  (12979), 0xBC thrown off a ladder that flew, **0xBD grabbing the prize** (12997-13001; the opponent gets
  end_flags 0x800).
- The prize grab in the winning replay: 12997, 12998 (the mash), 12999, then 13000 with the win message. 13001 is
  the reach that fails, so the tags of 13000 and 13001 are swapped.
- `ladder_pose` builds the ladder's rotation and places the climber; blocking on a ladder uses the
  ladder poses (0x4C steps 5-7, 0x4D step 4); a strike on a climber gives 0xB2, which
  may knock it off (0xB3); a charged run tips a
  ladder.
- **Setting up a ladder can be interrupted:** its legs open 23 ticks after it is put down, if the wrestler is still in
  0x8D. If it was hit out of 0x8D by then, the ladder topples, either way at random.
- **Whipping a wrestler into a ladder** hurts it (0x35, or 0x2D one time in ten) and topples the ladder; with someone on
  it, a normal whip topples it half the time and otherwise shakes it, and a strong whip always topples it.
- **Knocking a ladder** (`object_set_motion`, read 2026-11-02): each cause (`how`) has a topple chance:
  0, 1 and 5 never; 2, 3, 4 and 11 always; 6 and 7 always when nobody is on it, else **25%**; 8, 9 and 10
  always when empty, else **50%**. A topple sets flags 0x4000 (falling) and pushes it along the given
  direction at 5-7 with a random spin; otherwise it wobbles (flags 0x2000) for **9-18 frames** (cause 0)
  or **20-39 frames** and settles back. Its callers are the charged run, strikes, the ladder states
  (knocked off, falling, jumping off, the prize grab), dives, thrown objects and the ladder itself.
- The CPU: modes 133 / 135 / 139 (go for object 6, climb) and 138 (on the ladder); `ai_ladder_climbers`.

## Tables and the steps

- Four raised places (location 0x40 / 0x80 / 0x100 / 0x200; 0x20 on top). The three tables at 0x40,
  0x100 and 0x200 can break: `g_tables_intact` (0x8016B928) bits 0x04 / 0x08 / 0x10.
- Climbing on: 0x6F (`state_6F_climb_onto`, needs the table's bit; 13016) or from a run (0x9B);
  getting off: 0x6E (13017).
- Putting the opponent on a table: C-up in the lock-up with it to the side or behind (`lockup_place_move`:
  zones 25-27 the announce table, 166, 156-159 and 196-199 the backstage ones; C-down slams the head into it instead) →
  0x0F / 0x10, then the opponent lies on it (0x31).
- **A move landing on a table breaks it** (`move_table_break`): sound 51, its break animation,
  `arena_zones_swap` 2 / 3 / 4 (the broken table's collision), and 0x8009FE68 bit 0x40 for the first.
- In RAM the table slam ran about 180 VIs in 0x55 / 0x56, then the defender lay in 0x31.

## Open

- Where exactly the probe points sit: the count is fixed by type (0x800528F0: 2 for types 0-10, the sticks;
  4 for 11-17 and 22-24; 8 for 18-21 and 25, the ladder), and the positions follow the object's bound model
  (0x80024F84 binds it by type); reading them once from RAM would confirm.
- ~~Which zone allows which crowd weapon (the area data's +8)~~: zones do not choose the type (code 2026-11-02).
  `weapon_pick_type` reads the **wrestler's** attribute record: attrs +8 (nonzero) forces a type through the
  byte table at 0x8014E05B (values 1-9 -> type 0, 10-14 -> 1-5, 15-23 -> 7-15, ...), the wrestler's own
  weapon; attrs +9 allows the 80% special; otherwise a random allowed entry of `g_crowd_weapon_types`
  (0x8014E064). The segment flag +0x28 0x20 only says a weapon can be taken there.
