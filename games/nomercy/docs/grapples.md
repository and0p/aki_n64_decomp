# No Mercy: grapples, the lock-up and grapple moves

Read from the code (2026-11-01 / 02) with RAM checks from Andrew's save states (light, strong,
running, rear and ground grapples, the table slam, an L deflection). Names in `symbols/nomercy/`;
World Tour's equivalent is `../../worldtour/docs/grapples.md`. Frames are game frames.

## The attempt: state 0x50 (`state_50_grapple_attempt`)

A from standing (`input_a`), from a get-up (A held, `get_up_finish`), from the run or
from 0x22 (A alone) starts 0x50.

- **Step 0-2:** on the apron it slides along the apron line (11794); otherwise it may walk
  (`walk_step`) and turns toward the opponent (341 / 512). `input_press_kind` reads the press: **B
  turns it into a strike** (0x22); a **hold sets grapple_flags 0x04, a strong grapple**; `grapple_attempt_double`
  can take over (two attackers on one target). Any weapon is dropped; `grapple_attempt_start_anim` picks what the
  attacker plays: a grab move (86-94, grapple_flags 0x08) at a running opponent that was whipped (its run_flags 0x220) or
  is coming head-on, else the reach animation (11892 / 11896, +1 strong; 11901 from the floor up at an opponent in the
  ring or on a raised place).
- **Step 4, the reach** (step 3 only drops the weapon and starts the animation): it keeps turning toward the target (34
  units a frame) until the animation's active window ends (anim_frame vs anim_player +9); every frame
  `grapple_attempt_target` looks for a wrestler in reach (`hit_candidates`), and a hit goes to
  `grapple_attempt_resolve`. From the floor at someone in the ring or on a raised place, the test
  `grapple_attempt_from_floor` picks the reach 11901 in step 3.
- **Whiff:** the animation of step 4 (or 5, a running attempt past the hit window) ends, then 0x30 and standing.
- The moves 86 / 88 / 90 / 92 / 94 are the grabs of a running opponent and 96 the two-man grab
  (attempt animations through `move_anim_id`).

## What a connecting attempt does (`grapple_attempt_resolve`, 0x801269DC)

- From behind (`relative_position` bit 0x08): grapple_flags 0x80, a **rear grapple**.
- A defender caught taunting (0x1B) loses 10 spirit. No grapple on a lying wrestler (action_flags 0x08)
  or one held by someone else. The defender drops any weapon.
- **A defender on the turnbuckle or diving** (+0xF4 bits 0x0F, 149 step 3, states 121-125 with action_flags 0x01 clear) is
  caught when the attacker is in the ring and not running: **0x88 / 0x89** (catching a flyer; then move **141**, or
  **142** when the two face more than about 90 degrees apart).
- Not rear: a defender in the **L evade 0x6B with count_timer 4 or less** (a 5-frame window) in the
  same place **deflects** it: 0x6C / 0x6D; against a running grapple the defender **counters**: 0x5B
  with move 90 against the runner's 0x5C; `timed_press_check` op 3 (a timed L) can also deflect.
- Two simultaneous attempts (the defender in 0x50 step 4 before frame 3): grapple_flags 0x200000. The timed A
  press (`timed_press_check` op 4) starts the same clash, but only for a defender in 0x32, 0x33 or 0x35, the states
  that record the press: it cannot pass for one slumped in the corner (0x18), so no clash starts there.
- After a deflection, the counter with move 90 or the yank down, `grapple_attempt_resolve` returns 0 and
  `state_50_grapple_attempt` carries on: the attacker's slide (2.0), bounds and `move_event` still run that tick, with
  the attacker already in its new state (0x6D, 0x5C or 0x40) at step 0.
- **Both "across the ropes" bits together** (from the code, 2026-12-29; not seen in play): `grapple_start_pair` sets
  0x400 for an attacker on the apron and 0x200 for a defender on the apron, each on its own. The usual attempt
  cannot reach that: an attacker on the apron gets grapple_flags 0x20 (`grapple_attempt_start_anim`), and
  `hit_candidates` kind 0 then leaves out anyone on the apron or the floor; the running grab (step 8) needs the ring,
  the floor or a raised place. The grapple out of the get-up crouch (0x4F step 2 with R and A, into 0x50 step 7)
  sets no 0x20 and has no place test, so a wrestler who got up on the apron can reach another standing on the same
  apron from the front, and both bits are set (from behind it is the rear hold instead). The readers then disagree
  about which bit wins.
- A defender held upside down in the corner (0x34, frame_flags 0x08) in the ring: 0x40 / 0x41 (the yank down).
- From the floor at the apron: `grapple_start_pair`. Otherwise, unless a double team takes over
  (`grapple_double_team_check`), `grapple_start_pair`. A grab (grapple_flags 0x08): 0x5B / 0x5C, or
  with 0x1000 a double-team lock-up with third_slot.

## Which grapple (`grapple_start_pair`, 0x80126EEC)

From where both stand, through `wrestler_pair_set_state_move`:

| Where | States | grapple_flags |
|-------|--------|---------|
| on a ladder | 0xB4 / 0xB5 | |
| from the apron, from behind or at a defender slumped in the corner with its back to the turnbuckle | 0x7F / 0x80 | |
| floor to apron | 0x9C / 0x9D | 0x20000 |
| floor to ring (or a raised place) | 0x86 / 0x87 | 0x40000 |
| at location 0x400 (the cage) | 0xCD / 0xCE | |
| running | 0xA0 / 0xA1 | 0x40 |
| standing (normal) | **0x51 / 0x52** | 0x800; or, without 0x800, 0x400 / 0x200 for apron sides, 0x100 a defender slumped in the corner (its frame_flags 0x02 / 0x04, state 0x18) |

grapple_flags is copied to the defender when the grapple starts (without 0x04 for 0x51 / 0x52 and 0x7F / 0x80), except
for the ladder, cage and running pairs.

## The lock-up: 0x51 (attacker) / 0x52 (defender)

grapple_flags 0x100, read earlier as a staggered opponent, is an opponent **slumped in the corner**: `grapple_start_pair` sets it from the defender's frame_flags 0x02 / 0x04, which only the corner slump 0x18 sets (steps 4 / 5; code 2026-11-03). Its move table (0x80146A00, moves 108-136) is the corner grapple moves. Seen in RAM 2026-11-03 (`pad script nm_corner_lockup.json (removed with the trace harness, 2026-12-14)`): a whip into the
corner (C-down) leaves the opponent in 0x18 (frame_flags 0x05, held there by its stick); a lock-up there gets
grapple_flags 0x100 and 11913 / 11914; L plays the flip 0x3E / 0x3F (12074 / 12075) into 0x34; A and B start 108
and 113, which chain into the holds 305 / 307 (0x48 / 0x49). L in a normal lock-up instead goes to step 10 and
switches to the rear lock-up (grapple_flags 0x880).

Front lock-up animations 11905 / 11906, rear 11909 / 11910 (11918 a defender slumped in the corner); the
defender's animation comes from `grapple_defender_anim`.

The attacker's steps (`state_51_grapple_attacker`, read 2026-11-02; pose_flags 0x2000 throughout):

| Step | What happens |
|------|--------------|
| 0 | clears reversal_flags's low bits, `grapple_anim_attacker` sets the attacker's lock-up animation and slide |
| 1 | `lockup_slide_in` until both are in place; then two simultaneous attempts (grapple_flags 0x200000) → step 8, a running grapple (grapple_flags 0x240 or 0x140) → step 4, otherwise step 2 |
| 2 | first frame: the pair record (`g_grapple_pairs`): distance 53.5 rear (grapple_flags 0x80) / 73.5 front, angle = facing + 180°, the d-pad counter cleared. Every frame `grapple_walk` and `grapple_timer`: 1 → step 3, 2 (time out or R) → step 7 with state_flags 0x01 |
| 3 / 4 | state_flags 0x02 and `lockup_input`: 2 = nothing usable yet, back to step 2 (state_flags 0x02 off); 3 = the defender reversed: state_flags 0x04 and the attacker plays the defender's part 1; 4 = L, switching front <-> rear: step 10, state_flags 0x08; 1 = both states already set (whip, shove, table); 0 = a move started: step 5 or 6 |
| 4 (a move started) | a defender slumped in the corner (grapple_flags 0x100) with move flags 0x100000: 12099 front / 12101 rear first, then step 5; otherwise step 6 |
| 5 | waits for the animation |
| 6 | starts the move: the move's part 0 (`move_anim_id`), state **0x55** |
| 7 (release) | `pair_follow` keeps the pair in bounds (unless grapple_flags 0x700); at the end both unpair; on the apron (grapple_flags 0x200) 12531 and step 9, otherwise `wrestler_settle_pose` |

The defender (0x52) follows the attacker's state_flags (0x01 released, 0x02 move chosen, 0x04 reversed,
0x08 switching front <-> rear) like World Tour's defender reads the attacker's bits.

- **Slide in:** `lockup_slide_in` / `lockup_slide_in_defender` place both over the first frames; the
  pair record `g_grapple_pairs` (0x80159290, 24 bytes per slot) keeps the distance: **73.5 front,
  53.5 rear**.
- **Time limit** (`lockup_time_limit`, `grapple_timer`): count_timer starts at **150 frames, 210 for a
  strong grapple, 90 when the defender is in finisher mode**, and counts down; **R alone** sets it to 0
  (letting go). At 0 the release plays: 11907 front / 11911 rear, 11915 / 11919 on an opponent slumped in the corner,
  11923 / 11927 on the apron.
- **Walking while grappled** (new since World Tour; `grapple_walk`): holding the d-pad 7 frames
  (`aux_timer`, +0xD0) switches walking on. In a normal standing grapple (grapple_flags 0x800) a direction within about
  20 degrees of the facing (or of its back) walks both wrestlers that way at the pair distance; other
  directions turn the pair 45 units (about 4 degrees) a frame away from the one pressed, until the attacker's
  back is to it. Across the ropes (0x600) the d-pad along the rope moves both 2 units a frame along it.
  `keep_in_bounds_pair` keeps them inside.
- **The attacker's choice** (`lockup_input`, from the latched buttons pressed2 and the d-pad):

| Input | Result |
|-------|--------|
| A / B, front | move from 0x801469D0 [strong][B][dir], dir 0 none, 1 left / right, 2 up, 3 down: weak A 1 / 2 / 3 / 4, weak B 5 / 10 / 15 / 20, strong A 25 / 30 / 35 / 40, strong B 45 / 50 / 55 / 60 |
| A / B, rear | 0x801469F0 [strong][B][any dir]: moves 73-80 |
| strong grapple with finisher mode ready (grapple_flags 0x400000) | move **70** (front) / **81** (rear), the finisher |
| A+B in a strong grapple started in finisher mode (grapple_flags 0x01) | 70 / 81 from the opponent's slot: its own finisher (not with its role_flags 0x01) |
| A+B+L+R in the same, tag | 70 / 81 from the partner's slot: the double-team finisher |
| L (normal lock-up, not after a side switch: scratch_flags 0x08) | return 4: step 10, switching to the other side (front <-> rear) |
| L at an opponent slumped in the corner, front (grapple_flags 0x100) | 0x3E / 0x3F: the flip into the corner, hung upside down |
| C-down (pressed2 0x04; not across the ropes or from behind, grapple_flags 0x680) | the whip (0x0B / 0x0C), or the drag 0xD0 / 0xD1 when `lockup_place_move` returns 2 |
| C-up (pressed2 0x08; not 0x700 or from behind) | a place move when `lockup_place_move` returns 1: a shove off to the floor, or up into the ring or onto a table |
| C-right in a cage match (not from behind or at the corner, 0x180) | whip into the cage (grapple_flags 0x10000000, 0x0B / 0x0C) |
| from behind, C-down / C-up (when nothing above matched) | 0x7F / 0x80 the **hold from behind** (standing, arms hooked), or 0x81 / 0x82 the carry (lifted onto the shoulders) |
| running at an opponent on the apron (grapple_flags 0x240) | move 145; a move with record flags 0x1800 from the apron goes to 0x59 / 0x5A |
| running at an opponent slumped in the corner (0x140) | 108, from behind 130 |
| across the ropes (0x600) | finisher mode ready: the apron special 147 (defender on the apron, 0x200) / 151 (attacker on the apron) when `move_allowed`; A / B: 145 / 146 or 149 / 150 by strong; C-down: the pair 0x11 / 0x12 (defender on the apron) or 0x13 / 0x14 |
| an opponent slumped in the corner (0x100), A / B: the corner moves | 0x80146A00 [rear][strong][B]: 108 / 113 / 118 / 123 front, 130 / 132 / 134 / 136 rear; finisher mode ready and strong: 128 / 138 (also A+B+L+R in a tag match on the partner, and A+B at an opponent without role_flags 0x01 on its own slot) |
| a defender of 400 lb or more (trait WeightSuperHeavy, 0x1000), against a move without flags 0x2000 | moves 159 / 161 (in a chained move, 0x5D / 0x5E, he turns it around after one frame: the attacker is the one thrown) |

- **The defender's reversal try** (`grapple_defender_input`): one try for each side the lock-up takes
  (reversal_flags 0x08 marks it used; `state_52_grapple_defender` clears it at step 0, again when the walk round
  ends, step 10, and for both wrestlers when a clash ends, step 8). So an attacker who walks round to the back gives
  the defender a second roll, and a third on walking back. Only while it is in finisher mode or the attacker is not. Any of A / B / L / R (wrestlers with
  trait WeightSuperHeavy (0x1000) always count as pressing) rolls `chance_roll` kind 1: spirit 100 / 81 / 61 / 31 /
  11 / below → **500 / 333 / 250 / 125 / 62 / 31 per mille**, doubled when the defender is the bigger
  wrestler (attrs +0x15 / 3 higher), and against a strong grapple ×4 at health_eff 192+ or ×2 at 128+;
  wrestlers with trait WeightSuperHeavy (0x1000) use kind 8 instead (500 − 10 × spirit deficit). Success sets
  reversal_flags 0x04, which `grapple_reversal_start` turns into the reversal when the move is reversible
  (move flags 0x01): rear lock-up move 162 for a defender who can counter, else 85 (strong) / 84; on
  the apron 148 / 152; front: the move's own reversal (`move_anim_offset`).
- **Move reversals** (`reversal_check`): when a move follows another, a reversible move (flags 0x01) against a
  defender of 400 lb or more (trait WeightSuperHeavy, 0x1000), in finisher mode or against an attacker who is not, is
  reversed at `chance_roll` kind 8: **500 − 10 × max(0, attacker spirit − defender spirit) per mille**. Its three
  callers are all in `move_chain_check` (the corner follow-ups 108-123 and the second moves against such a
  defender), so it never applies to a move chosen in the lock-up: that one is reversed only through the try above
  and `grapple_reversal_start`.

The CPU in the lock-up: AI modes 25 (choose a move after a wait from the style tables), 111 / 112 (whip,
rear), 102 (place by direction), 117, 120; see `ai.md`.

## Grapple moves: 0x55 / 0x56 and what follows

A chosen move puts the attacker in **0x55** and the defender in **0x56** (paired, ~180 VIs for the
table slam), both playing the move's two parts through `move_anim_id`. The attacker's frame (read
2026-11-02):

1. `move_follow_up` first (a move with record flags 0x1800 hands over to 0x59 / 0x5A; on the floor or a raised
   place it plays move 287 instead).
2. Apron moves (grapple_flags 0x600) move both wrestlers between ring, apron and floor by the animation's end
   place (1 ring, 3 apron, 2 floor) and `pair_follow` carries the defender through the ropes (a turn of
   768 or 3072 by the facing); others keep the pair inside with `state_bounds`.
3. **Mid-move reversal:** when the defender's reversal_flags has 0x02 (`reversal_check` passed) and the
   animation reaches the move's reversal frame (anim player +0x2F8), the attacker switches to the
   reversal animation (part 1) and the defender takes over.
4. Every frame `move_table_break` (a move breaking a table) and, on frame 1 of a move with flags
   0x80000, the defender's misc_flags 0x400; `object_spawn_for_move` (props in moves).
5. `move_event(0x2480)`: at the end of the animation **the move's damage is applied** (0x2000), a chain is
   tried (0x400) and the move is counted (0x80).
6. (Checked 2026-11-02.) For apron moves the attacker's location is set from the animation's end place
   right away; until the record's crossing frame (file 703 byte 16) the pair still counts as in the ring
   and `pair_follow` pulls the defender at 4.0, afterwards at 6.0. The defender (0x56) does the same, and
   when it wins the reversal it re-pairs the two the other way round (`wrestler_pair_set_state_move` 0x55
   / 0x56) and counts it; at its end it takes its escape time (op 2), applies the end pose / turn and
   `move_aftermath_check`. The start of every paired state places both wrestlers with
   `pair_scripted_place` (`animation_data.md`).

Then:

- **0x30 → 0x4E / 0x4F**: the attacker crouches / stands (12153, 12157, 12171), the defender goes down
  (0x31) or gets up through 0x4F.
- **Follow-ups**: a move with record flags 0x1800 goes on through **0x59 / 0x5A** (`move_follow_up`); the follow-up
  move number (move +4) is what `move_chain_check` reads at the end.
  The follow-up, chain and reversal moves are a base number **plus 1-4** from `move_anim_offset`: a 2-bit
  entry per move animation code in the wrestler's variant set (attrs +0x01; `damage_and_spirit.md`).
- **Chains**: when the animation ends in pose 6 and the move has no follow-up, both go back into the
  lock-up (0x51 step 2, grapple_flags 0x880 plus the strong bit): grapple moves that chain into another
  grapple (`move_chain_check`); some chain into a second move through **0x5D / 0x5E**.
- **A reversal out of a carry or pick-up, or a chained follow-up**: 0x5F / 0x60 (`move_chain_check`, `state_82_carried`,
  `state_39_pickup_defender`). Out of a carry it is the carried wrestler's own move from slot 168; of the three moves the
  roster has there, two go on into a pin of the carrier (record flag 0x200).
- `move_aftermath_check`: bleeding or a TKO stagger after a move (World Tour's rules).

## The whip: 0x0B / 0x0C

C-down in the lock-up (`lockup_place_move` → `whip_direction`): the attacker 0x0B, the runner 0x0C
(entered from 0x52). Outside cage matches the direction is aimed at a side; with something close
beside or behind, the whip becomes a head slam into it (`whip_target`). C-up instead starts the place move
`lockup_place_move` finds that way: a shove off to the floor (0x0D / 0x0E) or putting the opponent up (0x0F / 0x10;
zones 29-54 the ring from the floor, 25-27 the announce table); not over the ropes in the ring under the battle royal
rule (g_match_rules 0x400).

**Aiming** (`whip_direction`, 0x8011B168; code, checked in RAM 2026-12-13 with the bot in `tools/bots/nomercy2`):
the d-pad names a world direction, not one relative to the pair: UP +z, RIGHT +x, so the diagonals are
the corners, UP+RIGHT (+230, +230), DOWN+RIGHT (+230, −230), DOWN+LEFT (−230, −230), UP+LEFT (−230,
+230). A choice within 768 angle units of the whipper's own facing (a whip into the whipper itself)
is replaced by the side, or for a diagonal the corner, nearest behind the whipper; with no d-pad it
is the side nearest behind. In RAM, a whipper facing 1798 sent UP+RIGHT to the top-right corner and
the other three diagonals all to top-left (UP+LEFT by its own direction; DOWN+RIGHT at 1536 and
DOWN+LEFT at 2560 both within 768 of the facing, so swapped for the corner behind). So from one
lock-up only the corners away from the whipper's front can be reached. At an opponent already
slumped in the corner the whip goes to the opposite corner.

**The corner slump as a target** (RAM 2026-12-13): a whipped runner that reaches a free corner slumps
(0x18). Steps 0-1 (the turn into the corner and the hit) last about 19 ticks; step 4, held by the
escape count (`escape_time` op 2: 100 − (spirit / 2 + health / 4), with `recover_tick`, so mashing
shortens it), lasted about 20 more at full health; step 5 is the rise. `grapple_start_pair` makes a
grab a corner one (grapple_flags 0x100) from the defender's frame_flags 0x02 / 0x04, which only steps 4-5
set, so a grab has to land in that window. A slumped player who pushes the stick keeps step 4 going
(the escape count is held at 0, as on the ground), which is how a test with P2's stick held got the
corner lock-up menu from a walk-up grab (B → 113, strong A → 118, L → the hang 0x3E / 0x34). A CPU
never does that: slumped in the corner (situation 20) it is in mode 31 and mashes (`ai.md`).

The runner (0x0C, read 2026-11-02) is pushed off at **walk_speed(w, 8)**, double the normal speed,
along the whip direction and then simply becomes an ordinary run (state 0x03) with run_flags 0x20
(being whipped). Slammed into a corner, wall or cage close beside or behind the whipper instead (`whip_target`), it
plays 12000 / 12824; if it reverses the slam it plays 12001 (12826 at the cage) and the old whipper 12002 (12825).
Whoever reverses a whip gets generic move 4 and its spirit.

**The whip reversal** (`whip_run_inputs`, the runner): in the ring, only for wrestlers with trait
attrs +0x34 0x2000, while being whipped (run_flags 0x20), in finisher mode or against a whipper who is not,
on the way into a corner (run_flags 0x08, not 0x80) and not yet tried: pressing A / B / L / R **between 75.3 and 175.3
units** from the corner it runs toward uses the one try and rolls `chance_roll` kind 3 (spirit 100 / 81 / 61 /
31 / 11 / below → **1000 / 500 / 333 / 250 / 200 / 125 per mille**); success sets run_flags 0x800 (A) or
0x400 (otherwise), the two reversal kinds.

## Ground grapples, pick-ups and carries

- **Ground grapple:** A by a downed opponent: 0x46 (stepping into place at the head or legs, 12168,
  then the move's own animation) with 0x47 (that + 1), then what the move's record says: the hold **0x48 / 0x49**
  (action_flags 0x40 / 0x80) or the pin pair **0x4A / 0x4B**. For one move, Head Pound, these are 15909 / 15910 and
  the hold 15911 / 15912. The submission and its escape are in
  `pins_and_holds.md`. `ground_grapple_start` picks the move by head / legs, face up / down and
  whether the opponent lies flat or sits up / is on all fours (action_flags 0x10): eight moves, 236-250.
- **Pick-up:** R by a downed opponent (AI mode 19): 0x38 / 0x39, resisting at `chance_roll` kind
  11 (spirit 100 / 80 / 60 / 40 / below → 600 / 400 / 300 / 200 / 100). There is no roll at 129 health or more, for a
  ringside ally, or when only the attacker is in finisher mode. When it succeeds, one lying face down or on all fours
  is held in the squatting rear grapple (11909 / 11910) and answers with its own move 84 (750 in 1000) or 85 (0x5F /
  0x60); one lying face up or sitting gets up and leaves the attacker off balance (0x33: 12182, 12184, 12214 and 12216
  end in pose 3).
- **Lifts and carries:** 0x34 held upside down (12076, dropped 12081; escape_time op 7); 0x7F / 0x80 the
  hold from behind (0x80 struggles 12642, breaks out 12648, is let go 12646, escape_time op 5); 0x81 / 0x82 the carry
  (escape_time op 6); lifting at `chance_roll` kind 10 (1000 in finisher mode, else by the size
  difference attrs +0x15 / 3 and the other's health).
  **A bug of the game:** `state_81_carry` ends the lift on one tick and sets `Holding | BreakUpTarget` only from the next.
  On that tick (the 75th) the carrier is not Busy either, so a third wrestler's ordinary strike knocks them away, and
  nothing tells the carried one: 0x82 goes on in the air until `escape` runs out, then 0x5F / 0x60 plays with move 168
  on the former carrier wherever they stand, who takes the damage. Seen in the real game 2026-12-31 (replay `Carrier
  Struck As The Lift Ends, Carried Man Hangs In The Air`, tag BUG): 143 ticks in the air, the carrier hurt from about
  125 away.
- **Corner:** 0x3F reversing in the corner and throwing the other wrestler there instead (12082),
  0x3E the flip into the corner hang (12074; swapped 12083), 0x3A / 0x3C / 0x40 pulling out of the corner,
  turning round in the corner, pulling down from the hang (table below).
- **Double teams:** 0x83 / 0x84 / 0x85 (`grapple_double_team_check`, the partner joins a lock-up).

### Double teams (code 2026-11-02)

`grapple_double_team_check(joiner, held)` runs from `grapple_attempt_resolve` when a wrestler grapples
someone already held. It starts a double team only when all of these hold:

- the held wrestler is in 0x52 (grapple defender) with grapple_flags 0x800 (a normal standing grapple), and its
  `count_timer` is below 11;
- the `location` words of the joiner, the held wrestler and the held wrestler's opponent share a bit of
  0x3C5 (ring, floor or one of the raised places; never the apron).

It picks a position bit for the move from the two attackers' rear flags (grapple_flags 0x80 on the first
attacker, the held wrestler's `opponent`, and on the joiner): neither behind 0x1000, one of them behind
0x4000, both behind 0x2000. `double_team_grapple_start` then sets:

| Who | State | Links |
|---|---|---|
| the first attacker (the held wrestler's opponent) | 0x83 | `pair_slot` = joiner, `pair_slot2` = held, `third_slot` = joiner; grapple_flags gets the position bit and the joiner's 0x04 (strong grapple); update_flags 0x06 |
| the joiner | 0x84 | `opponent` = held, `third_slot` = first attacker; grapple_flags keeps only 0x18080 and takes the position bits; update_flags 0x02 |
| the held wrestler | 0x85 | `opponent` and `pair_other` = first attacker, `third_slot` = joiner; update_flags 0x02 |

All three get action_flags 0x01. By `angle_diff` of the two attackers' facings, one gets grapple_flags 0x8000 and the
other 0x10000 (the left and right sides).

State 0x83 step 0: `double_team_place`, then the move from the first attacker's own move set: slot 163
(0x1000), 164 (0x2000) or 165 (0x4000). With grapple_flags 0x08 it instead starts the next move after the current
one (`move_slot`, `move_num` + 1). The animation style is the mirror bit for 0x1000 / 0x2000 (grapple_flags 0x8000)
and the rear bit otherwise; `stats_count` records the move against the opponent. Step 1 slides into place
(`double_team_slide`); step 2 runs `state_bounds`, `move_table_break` and `move_event`. The joiner (0x84)
plays its side and gains spirit by the move record's +0x07; the held wrestler (0x85) is moved to the
attacker's pelvis and ends with `move_event(31232)`.
- **Drag:** 0xD0 pulling the opponent through a doorway to another area (12040, then 12042: 10 steps of 9, then
  `area_change`), 0xD1 being dragged (12041 / 12043). C-down in the lock-up starts it only at a wall that is a doorway
  (+0x28 0x200, `lockup_place_move`); without one the same press is the whip.

## Small paired moves: 0x3A-0x41 (read 2026-11-02)

The attacker states 0x3A, 0x3C and 0x40 place the pair (`pair_scripted_place`), slide (`pair_slide_step`)
and end through `move_event`; the receivers 0x3B / 0x3D / 0x41 share one handler that plays the
attacker's animation + 1 and settles by the end pose (`move_event` 0x200).

| Pair | Control | What it is |
|---|---|---|
| 0x3A / 0x3B | **R** at an opponent slumped in the corner (frame_flags 0x01, not 0x02), both in the ring, within 120 (`input_r`) | pulling it out of the corner (12066, or 12068 on an opponent with pose_flags 0x01) |
| 0x3C / 0x3D | **L** at the same slumped opponent (`input_l`, and the C-button code beside `input_c_left_held`); within 85 of a dazed opponent (0x32) it is 0x97 / 0x98 instead | turning it round in the corner (12070, or 12072 on one with pose_flags 0x01). Nobody goes up the turnbuckle: 12071 ends in pose 8 and 12073 in pose 7, and `wrestler_settle_pose` puts both back in the slump (0x18 step 3) with pose_flags 0x01 set or cleared (end poses read from the ROM 2026-12-31) |
| 0x3E / 0x3F | **L in a front lock-up on an opponent slumped in the corner** (`lockup_input`, grapple_flags 0x100 without 0x80; corrected 2026-11-03 from the asm: the test sits in the corner branch, so it needs the corner) | the flip into the corner, hung upside down by the legs: 0x3E 12074, 0x3F the attacker's animation + 1 (12075), then 0x34 hanging (12076, dropped 12081) |
| 0x3F reversed | the held wrestler has reversal_flags 0x02 / 0x04 | 0x3F plays 12082 and re-pairs 0x3E / 0x3F the other way round; 0x3E then plays 12083 |
| 0x40 / 0x41 | **L or R** at an opponent with frame_flags 0x08 (hanging in 0x34, or 0x2D), and `grapple_attempt_resolve` on a defender in 0x34 | pulling the hanging opponent down out of the corner (12077) |

## Open

- **The running corner grab** (RAM 2026-12-13, bot in `tools/bots/nomercy2`): running at an opponent slumped
  in the corner (whip, then a run with the corner's diagonal), A pressed 170-190 away while the
  opponent was still in 0x18 step 1 gave the corner running grab (grapple_flags 0x140, then move 108); A
  pressed at the same distances after a run started 4-26 ticks later, with the opponent in step 4 or
  5 when pressed, gave a plain running grapple 0xA0 (grapple_flags 0x840) or an attempt that missed. That
  is the wrong way round for `grapple_start_pair`, which reads the defender's frame_flags 0x02 / 0x04
  (steps 4-5 only). Not settled: what the grab reads at the moment it resolves (the attempt is
  0x50 step 8, entered on A released), or whether something in the late case clears the bits.

- ~~0x51's step list in full~~ (code 2026-11-02, `state_51_grapple_attacker`): step 0 clears reversal_flags's low
  bits and starts the attacker's lock-up animation; step 1 slides in (`lockup_slide_in`) and then goes to
  step 8 (the clash, grapple_flags 0x200000), step 4 (a running grapple at the apron / a corner-slumped target, 0x240 or
  0x140) or step 2; step 2 on entry (scratch_flags bit 0) fills the pair record (`g_grapple_pairs[slot]`:
  offsets 0, distance 73.5 front / 53.5 rear, the facing turned round) and every frame runs `grapple_walk`
  (so the walk can start at once) and `grapple_timer`: 0 stays, 1 -> step 3, 2 (the time limit) -> step 7
  with state_flags 0x01; step 3 -> 4; step 4 sets state_flags 0x02 and reads `lockup_input`: 2 nothing usable (back
  to step 2), 3 sets state_flags 0x04 and plays the defender's reversal animation, 4 -> step 10 with 0x08
  (switching sides); on 0, a move started, a target slumped in the corner (grapple_flags 0x100) whose move allows it (+0x20
  0x100000) plays 12099 / 12101 (rear) and goes to step 5 (waits for its last frame), else step 6, which starts the
  move's animation (speed 1 under grapple_flags 0x180, else 3) and state 0x55; step 7 (time out) follows the
  pair to the animation's end, unpairs, and with grapple_flags 0x200 plays 12531 and step 9 (`move_event` 0x200),
  else settles; step 8 (the clash) at the animation's end applies its own generic move 0's damage to itself
  and plays 11910; step 10 plays 0x2E99 / 0x2E9D (rear) and toggles scratch_flags 0x04 / 0x08, step 11
  follows the pair to the end, flips grapple_flags 0x80 (front <-> rear, 11905 / 11909), resets the time limit
  (`lockup_time_limit`) and returns to step 2. 0x55 / 0x56's damage lands at the end of the animation
  (`move_event` 0x2000) for every move.
- Decompiled and trace-checked 2026-11-02 (`games/nomercy/src/nm_grapple.cpp`): 0x50-0x52, the pair records,
  0x55 / 0x56, the move chains (the pose-6 lock-up chain, the 0x1E00 pin / hold chain into 0x4A / 0x4B
  or 0x48 / 0x49) and move_across_ropes_follow. `lockup_input` is now written out for every lock-up kind
  (2026-11-03, from the asm; the replays run all of it since 2026-12-27 except an apron move with record flags 0x1800 and
  the partner's finisher from behind or in the corner; two
  bugs fixed in the normal path that no trace reached: the finisher test is grapple_flags 0x400000, not 0x40,
  and the tag double-team finisher starts on the partner's slot). `lockup_place_move` (the arena-zone
  place moves), the double-team
  checks (`grapple_double_team_check`, `grapple_attempt_double`, `grapple_attempt_from_floor`),
  `object_spawn_for_move` and `move_follow_up` are decompiled since.
- `move_texture_stamp` (0x80142AE4) stamps the mark of the object a move spawned on the opponent's model
  (`texture_stamp_by_class`); it is not a move setter: the oracle keeps it a no-op. Renamed from wrestler_set_move_from 2026-11-03.
