# No Mercy: health, damage, the attitude meter and the odds

Read from the code (2026-11-02; `apply_damage`, `walk_speed`, `ai_perceive` and the chance tables
straight from the disassembly). Names in `symbols/nomercy/`; World Tour's equivalent is
`../../worldtour/docs/body_parts.md`.

## Health

- `health` (+0xAA) 0 to `health_max` (+0xAC), 255 at the start; `wrestler_add_health` caps and floors it.
- Every hit takes a quarter of its damage off health_max too (not below 64; a move with flags
  0x8000000 lowers neither), so a beaten wrestler cannot regain as much.
- `health_regen`: **every 60 frames adds attrs +3; with bonus_flags (+0xF3) 0x02, bleeding, every 90
  frames attrs +4** (corrected 2026-12-13 from the code, `nm_stand.cpp`; in RAM both wrestlers at 100
  health gained 4 every 60 ticks). It ticks only in standing (0x01, `state_01_stand`), which also clears
  down_count. (`run_in_fresh_clear`, once
  read as a regeneration gate, only clears a run-in's fresh flag entrant_flags 0x02 when its health_max drops
  below 249; code 2026-11-02.)
- Thresholds in the code: 0 rolls a run-in for that side (below); below 49 an attacker gains 3 more
  spirit per exchange; below 50 the referee's count plays a sound; a fall raises health to at least 60
  (`fall_count_add`); below 100 weaker hit reactions (+14: the slouched fall); the CPU checks 64 and 128.
- **health_eff**: health, or health_max in finisher mode.

## Body regions

Five regions (`region[5]` at +0x2C4, floats). `wrestler_region_condition` returns the region's
condition, or 50 in finisher mode. Each hit lowers every region by the move's per-region damage
(hit_move +0x12 + i); the weakest region index is kept in +0xE7. The legs' condition (region 3)
slows walking (`movement.md`).

## Damage (`apply_damage`, 0x80112074, confirmed)

For the move in def->hit_move (copied from the attacker by `hit_move_copy`):

- D = hit_move +0x06 (or the alternate +0x1B when def +0x31E equals the move's non-zero s16 +0x1C; then
  misc_flags 0x4000 AltDamage; +0x1C is a move record id, the taunt or set-up the attacker did just before: 14
  records have one, such as "Scotty Worm Chop" after "Scotty WORM" and "People's Elbow" 1157 after its run-up
  2112), r = +0x0B the attacker's region used, k = +0x0C the defender's region hit.
- **Damage = max(0, trunc((condition(att, r) + 50) × D × 0.01))
  + max(0, (att.attrs[0x0A + r] − def.attrs[0x0F + k]) × D / 10)
  + max(0, (att.spirit − def.spirit) / 20)** (the last term only when D ≠ 0);
  **× 1.2 when the attacker is in finisher mode**.
- Then health − damage (mode 1 in 0x45 / 0x49 / 0x4B, 2 with move flags 0x8000000), the damage
  history, health_max − damage / 4 (at least 1 when D ≠ 0, not below 64), the region drops (changed by
  −0.5 to +1.0 in the ground hold 0x49 through the wrestlers' attrs +0x16 classes, table 0x801461C0), and
  `spirit_exchange`.

attrs +0x0A-+0x0E are strength by body region, +0x0F-+0x13 defence by region hit.

## The attitude meter (spirit, `spirit_update`)

- `spirit` (+0xAE) 0-100, a mode in meter_flags & 7 and a timer +0xB0.
- **Drift** (op 1, from standing): every 120 frames toward 50: +3 below 31, +2 below 50, −1 above 50;
  instead **−8 (to at least 1) while the wrestler is out of the ring and its opponent is in it**.
- **SPECIAL**: reaching 100 (`wrestler_add_spirit`) gives meter_flags 0x02 for **600 frames**, then 70 (99
  instead of SPECIAL when role_flags 0x01).
- **Finisher mode**: a taunt while SPECIAL (op 5, also from 0x0A, 0x1C and run-ins) gives meter_flags 0x04
  for **600 frames**, then 60: damage × 1.2, health_eff reads health_max, regions read 50, most
  escape times are 0, the lock-up time limit drops to 90 and reversals need it.
- **Empty**: reaching 0 gives meter_flags 0x01 for **300 frames** (spirit 0), then 40; the TKO check
  forces it (op 4).
- op 3 takes 60 frames off a mode; op 7 (after a fall) sets 50. A mode blocks `wrestler_add_spirit`
  (SPECIAL does not on the cage wall).
- **Exchange** (`spirit_exchange`): after a hit or move both sides gain the move's +0x07 (attacker) and
  +0x08 (defender), 3 more for an attacker below 49 health (not in 0x49), plus per-wrestler bonuses from
  0x801465B4 (by attrs +5) with +0xF3 bit 2.
- The HUD shows 99 at 100 outside finisher mode (`hud_spirit_value`; `finisher_full_spirit_roll` makes the
  same adjustment, so it is true only in finisher mode with full spirit).

## The odds: chance_roll (0x801128C8)

`chance_roll(kind, ...)` turns a stat into a per-mille chance and calls `chance_check` (capped 1000):

| Kind | Used by | Chance |
|------|---------|--------|
| 0 | ground grapple defence | spirit 100 / 81 / 61 / 31 / 11 / below: 500 / 333 / 250 / 125 / 62 / 31 |
| 1 | the lock-up reversal (`grapple_defender_input`) | spirit table 0x8014620E (as kind 0), ×2 for the bigger wrestler, ×4 / ×2 against a strong grapple at health_eff 192+ / 128+ |
| 2 | | health_eff ≥ 196: 3.9; 128: 7.8; 64: 15.6; 32: 31.25; else 62.5 |
| 3 | whip reversals, 0x04, 0x15 | spirit 100 / 81 / 61 / 31 / 11 / below: 1000 / 500 / 333 / 250 / 200 / 125 |
| 4 | bleeding (`move_aftermath_check`) | 1000 / (15 − the defender's attrs +2 − the move's bleed_class (+0x09) − the attacker's spirit / 30); w is the attacker, other the defender (callers checked 2026-11-02) |
| 5 | the TKO stagger (`move_aftermath_check`) | only when the **defender's** health_eff is below 25 (the second record is the one hit; the callers pass (attacker, defender), checked 2026-11-02): by the move's tko_class (+0x0A), 0x80146270 = 16 / 133 / 166 / 222 / 333 / 666 |
| 6 | the TKO recovery, per press (0x2E) | 1000 / (0x80146288[attrs +7] + 6 × (tries − 1)); the table is 17, 17, 12, 8, so the first press is 58 / 58 / 83 / 125 and each later try is harder |
| 7 | getting up dazed at once (0x31 to 0x32) | by health and (100 − spirit) / 40 |
| 8 | move reversals (`reversal_check`) | 500 − 10 × max(0, other.spirit − w.spirit) |
| 9 | crowd weapon | by attrs +6 |
| 10 | lifting | 1000 in finisher mode, else by the size difference (attrs +0x15 / 3) and the other's health (table 0x8014628C) |
| 11 | resisting a pick-up | spirit 100 / 80 / 60 / 40 / below: 600 / 400 / 300 / 200 / 100 |
| 12 | `timed_press_check` (below) | by the escape counter (+0xB4; 0x80146304): ≥ 120: 100, ≥ 60: 125, ≥ 45: 166, ≥ 30: 222, ≥ 15: 333, ≥ 0: 666; below 0 the lookup runs past the table and gives 0 |
| 13 / 14 / 15 | `timed_press_check` | 700 / 500 / 600 |
| 16-18 | knockdown falls (`strike_land`) | 100 × `fall_chance` (+0xE4) |
| 19 | knocked off a ladder (0xB2) | 10 × (0x8014631C[ladder_rung] + other.spirit / 5 − own spirit / 5); by rung 0, 10, 20, 30, 40, 30 |

## Attribute record (attrs, +0x2E4)

64 bytes per slot at 0x8009FE78 + 64 × slot (`match_load` points +0x2E4 at it). **`wrestler_data_unpack`
(0x800063BC) fills it from a bit-packed stream** (`bits_read`, most significant bit first), so the field
order and widths below are exact (read 2026-11-02). The packed source is the first 32 bytes of the slot's
276-byte wrestler record at 0x8009809C + 276 × k (then the names, "THE ROCK" / "ROCK", and more), filled
by the menus. **In the ROM each wrestler's packed attributes are a 32-byte file** (505, 507, 509 ... 677:
the 66 32-byte files each followed by a 184-byte file; The Rock 505, Steve Austin 507, Undertaker 509,
Triple H 521; the roster's attire descriptor +12 names the file, +10 the move-set file,
`animation_data.md`). Checked in RAM 2026-11-02 in a four-wrestler match: the four buffers equal those files,
and unpacking them gives the records at 0x8009FE78 exactly, except +0x15 (overwritten at match load by
`wrestler_set_size`: (weight - 100 lb) / 42, e.g. 7 → 4) and +0x38 / +0x3C (the has-move bits, below).
`nomercy_models.py attrs` decodes all 66.

The record is `struct WrestlerAttrs` in `symbols/types.h`. **The names in quotes are the game's own** (read 2026-12-24):
the create-a-wrestler editor's labels and value lists (ROM 0x142AD4 on), matched through `wrestler_data_from_choices`,
whose 55 choices are these fields. The CPU settings are hidden here; their labels are WrestleMania 2000's and VPW2's, whose
editors fill the same record by the same choices (VPW2's help texts, archive file 11, say what each does). Each was checked against what the match code does with the value.

| Offset | Bits | Name | Meaning (users in the match code) |
|--------|------|------|------------------------------------|
| 0x00 | 3 | `speed` | "Speed": 1 slow, 2 normal, 3 fast (`walk_speed`, so walk and run speed) |
| 0x01 | 4 | `move_variant` | "Counter/Reversals": the follow-up and reversal variant set (`move_anim_offset`, files 498-503): 0 heavy, 1 martial arts (only Ken Shamrock), 2 light-heavy, 3 only Essa Rios (file 501; no label). The editor offers three values ("Heavy", "Light-Heavy", "Martial Arts", in that order), so rows 3-5 are out of its reach; all six files differ and no roster wrestler has 4 or 5 |
| 0x02 | 3 | `bleed_tendency` | "Bleeding": 0 none, 1 rarely, 2 normal, 3 often (`chance_roll` kind 4 reads the defender's) |
| 0x03, 0x04 | 4, 4 | `regen`, `regen_bled` | "Recovery Rate": 2 slow, 4 normal, 6 fast; the second, half of it, once bled (`health_regen`) |
| 0x05 | 3 | `bled_spirit` | "Reaction to Blood": 0 panic, 1 normal, 2 aggression, 3 none: -1, 0, +1, 0 spirit a hit once bled (`spirit_exchange`) |
| 0x06 | 3 | `weapon_luck` | finding a crowd weapon; the floor AI's area moves |
| 0x07 | 3 | `tko_save` | "Endurance": 1 weak, 2 normal, 3 strong (`chance_roll` kind 6) |
| 0x08 | 5 | `own_weapon` | "Enter with weapon" (WrestleMania 2000): 0 for everybody, and no caller asks `weapon_pick_type` for it |
| 0x09 | 6 | `signature_weapon` | "Specific Weapon" (`weapon_pick_type`) |
| 0x0A-0x0E | 4 each | `attack` | "Offensive Strength": head, body, arms, legs, flying (`apply_damage`) |
| 0x0F-0x13 | 4 each | `defence` | "Defensive Strength" by region hit (`apply_damage`) |
| 0x14 | 3 | `dive_reach` | "Jumping Distance": 0 shortest to 4 longest (`dive_aim`, `move_metrics_measure`) |
| 0x15 | 5 | `weight_class` | replaced at match load by `wrestler_set_size`: (weight - 100 lb) / 42; / 3 compares wrestlers (lifting, the lock-up wait, the AI run chance) |
| 0x16 | 3 | `hold_skill` | "Submission Skills": 0 expert, 1 normal, 2 novice (hold damage, table 0x801461C0: +1.0 for an expert on a novice, -0.5 the other way) |
| 0x17 | 3 | `school` | 0 pro wrestling, 1 martial arts (Ken Shamrock), 2 hardcore (Mankind, Cactus Jack, Mick Foley); VPW2 labels it a stance: pro wrestling, martial arts, indie. Not read in the match |
| 0x18 | 4 | `ai_type` | "Type" of CPU play: 0 power, 1 technique, 2 flying, 3 rough, 4 single-minded, 5 strikes. The match reads it only for the tag partner (AI mode 15) |
| 0x19, 0x1A | 3, 3 | `ai_standing_list` | "Attack to stand", early / final stage (the opponent at 100+ health / below): 0 strikes, 1 grapples, 2 flying (`ai.md`) |
| 0x1C | 9 (u16) | `finisher` | "Finish to stand": its finishing move on a standing opponent (`wrestler_start_move`), a move number (its place in the move set; 0 none) |
| 0x1E, 0x1F | 4, 4 | `ai_down_list` | "Attack to down", early / final stage: 0 strikes, 1 ground moves, 2 flying, 3 pull it up |
| 0x20 | 9 (u16) | `finisher2` | "Finish to down": its finishing move on a downed opponent, a move number too (The Rock: 155) |
| 0x22-0x27 | 4, 3, 3, 4, 4, 3 | `ai_traits` | CPU: "Attacking" 0 strikes to 4 grapples; "Response to striking" and "Response to Grappling" 0 good to 2 bad; "Balance" 0 attack to 4 defence; "Ring out" 0 calm to 3 very rough (goes out for weapons), 4 dives; "Appeal" (taunts) 0 often to 2 never (`ai.md`) |
| 0x28, 0x2A, 0x2C | 12 each (u16) | `rivals` | **"Rival 1" to "Rival 3"**: roster ids (the roster word, the first u16 of the attire descriptor; every one in the ROM resolves to a slot), 0 none (The Rock: Triple H, Benoit, Undertaker). Not read in the match |
| 0x2E | 12 (u16) | `partner_id` | "Accompanied by": the roster id (roster word, as the rivals) that comes to the ring with it (Edge / Christian, Val Venis / Trish Stratus; 0 none): in singles matches (type 0x1000) a slot 2 / 3 wrestler whom slot & 1 names here (and 0x33 matching) becomes its ringside ally (role_flags 0x01) |
| 0x30-0x32 | 3 each | `rival_attires` | each rival's bank (attire 0-3); in a slot that holds several people the attire picks the person. Not read in the match |
| 0x33 | 3 | `partner_attire` | the companion's bank (attire 0-3), for the check above (Godfather: roster word 0x805 attire 0, the first HO) |
| 0x34 | 32 | `traits` | enum `trait`: "Stance" 0x3F8 (`anim_style_variant`), the weight in three steps 0x1C00 (below), "Irish Whip Evasion" 0x2000 (VPW2 and WrestleMania 2000 call it "Irish Whip": it can whip and be whipped at all), "Ring Entry" 0xF8000, dodging a whipped runner with L 0x700000, "Turnbuckle Climbing" 0x1800000, 0x10000000 has a companion. Three more bits are stored and never read: 0x2000000 / 0x4000000 (editor choice 16, VPW2's climbing choice against a downed opponent; 248 and 8 of the 256 named attires) and 0x8000000 (choice 39, VPW2's and WrestleMania 2000's mask that can be torn; Mankind and Cactus Jack). No roster wrestler has 0x2 (Hybrid) |
| 0x38 | 1 (u32) | `has_move_a` | **bits for moves the wrestler has**, set by `moveset_unpack` (below); 0 in every file |
| 0x3C | 1 (u16) | `has_move_b` | the same for a second list |
| 0x3E | 4 | `_unk3E` | not read in the match |

**The weight traits.** `wrestler_set_size` clears 0x1C00 and sets 0x400 under 231 lb, 0x800 up to 399 and 0x1000 from
400 on (VPW2's labels: junior, heavy, super heavy). The weight it reads is pounds less 100 (the menu adds the 100 back), so its limits read 131 and 300 in the code: The
Rock's 275 lb gives 175, and 175 / 42 = 4, the +0x15 seen in RAM. 0x1000 was described as "can reverse" until
2026-12-24. It is the weight: against moves with record flag 0x01 a wrestler of 400 lb or more may reverse, a lighter
one not.

**+0x38 and +0x3C are not stored traits.** `moveset_unpack` ORs in one bit for each listed move slot the
wrestler's set fills (non-zero `g_move_anims` entry): +0x3C from 0x8014DE2C (moves 70, 81, 94, 106, 107,
128, 138, 147, 151, 257, 262, 275, 155, 156, 157, 158 → bits 0x0001 to 0x8000 in that order) and +0x38 from 0x8014DEB4
(104 → 0x800000, 105 → 0x1000000, 256 → 0x20, 261 → 0x40, 263-274 → 0x80 to 0x40000, 278-281 →
0x80000 to 0x400000), plus 0x01 / 0x04 / 0x08 from the flags of moves 235, 265 and 266. So the
"move kind" bits that gate inputs and the CPU's move lists (`ai.md`) just mean **the wrestler has that
move**: an apron dive, a turnbuckle aerial, a rope move and so on.

**`move_anim_offset`** (0x800EC7D8, read 2026-11-02; the name is older): used by `move_chain_check`,
`move_follow_up` and `grapple_reversal_start`, it returns a base move number **+ 1-4**: a 2-bit value for
the current move's animation code from a table at 0x80090BA0 (ROM files 498-503, one per set; `animation_data.md`), the
row picked by attrs +0x01. So which follow-up, chain or reversal comes out of a move depends on the
wrestler's set as well as the move; the converter needs this table and each wrestler's set.

## Escaping while staggered: the timed press (`timed_press_check`)

**`timed_press_check`** (0x80132FFC, read 2026-11-02, disassembly checked later that day; it was called
`mash_escape`) passes kinds **12-15** in a register. It is a **timed press, not a mash**. Op 0 runs every
frame from `wrestler_update` and clears the checked bit 0x01. Op 1 runs from the staggered states (0x32 dazed,
0x33 off balance, 0x35 knocked back) and sets it: a new press of A / R / L records that button
(bits 0x04 / 0x08 / 0x10 in 0x80159458 + 2 × slot) and resets the count in 0x80159450 + 2 × slot;
every frame the same button stays held the count goes up (releasing clears the record); the state's
class bit is set alongside (0x32 step 1 → 0x20, 0x32 other steps → 0x40, 0x35 → 0x80, 0x33 → 0x100).
When something then lands, the caller asks for a button
(op 2 R: `strike_land`, `dive_counter`; op 3 L and op 4 A: `grapple_attempt_resolve`):
the check passes only when that button is the recorded one and has been **held for fewer than 3
frames**. The count is already 1 on the frame of the press, so that is a window of 2 frames, and the wrestler is not role_flags 0x01;
then it rolls `chance_roll` with kind 12 + the class (12 by the escape counter,
13 → 700, 14 → 500, 15 → 600), and on success the defender escapes
(`strike_counter_check` / the grapple reversal). Only **kind 2 is never
used**.

## Open

