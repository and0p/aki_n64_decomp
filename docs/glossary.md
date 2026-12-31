# Glossary

The words these notes and the decompiled code use with a fixed meaning. Game terms come first, then
the project's own. Where a detail is one game's, the entry says which.
[`engine_overview.md`](engine_overview.md) puts the game terms in order.

## The match

| Term | Meaning |
|---|---|
| Frame | One pass of the match logic, 30 a second. Every timer in the notes is in these frames unless it says otherwise. Not the same as a video interrupt (VI), of which there are two per frame. |
| `match_tick` | The function that runs one frame of the match: its phase machine, the wrestlers' update, the counts and the checks for a fall. |
| Phase | The stage `match_tick` is in: set-up, the wait before play, play, and the phases after the deciding fall. |
| Slot | One of the four places a wrestler can occupy in a match (0 to 3). Records, input and AI blocks are all indexed by slot. A slot can also hold a run-in. |
| Wrestler record | The fixed-size struct for one slot (`Wrestler`, in `g_wrestlers`). Its layout is in each game's `symbols/types.h`; the size and the offsets differ in every game. |
| Context | The struct a state handler is given in VPW2 and No Mercy (`WrestlerCtx`): the slot, pointers to its own and the related records, and this frame's input. World Tour, Revenge and WrestleMania 2000 keep the same things in `g_cur_*` globals. |
| Opponent | The wrestler a record currently points at as its target. A player changes it with C-right ("focus"). |
| Legal man | In a tag match, the wrestler of a team who is in the match and can be pinned. |
| Location | Where a wrestler is: in the ring, on the apron, on the floor, on a turnbuckle and so on. Bits in the record; the bit values differ by game. |
| Ring zone | Which part of the ring the wrestler's position falls in, set each frame from the position. |
| Run-in | A wrestler who enters the match from outside to interfere. |

## States

| Term | Meaning |
|---|---|
| State | What a wrestler is doing, as a number that indexes the state handler table. Written in hex with the game's own numbering (`0x31`); the same action has a different number in each game. |
| State handler | The function the table holds for a state. It runs once a frame for each wrestler in that state. |
| Step | A state's own progress counter, kept in the record. A handler is usually a switch on the step. |
| Setter | One of the functions that change a wrestler's state (`wrestler_set_state` and its variants). They save the previous state and clear the per-state fields. |
| Paired state | One of two states set together on two wrestlers for a move that involves both: an attacker state and a defender state. |
| Pair | Two wrestlers linked by a paired move. Also used for a cross-game match between two functions (below); the context makes clear which. |
| End pose | The pose an animation finishes in (standing, crouched, lying face up and so on), which decides the next state. |
| Settle | No Mercy's one-frame state 0x30, which reads the end pose and picks the next state. |
| Body function | A state handler's one-call body, named as the handler plus `_body`. |
| Line-up | A table that puts one game's states or AI modes beside another's (`states_and_modes.md`). |

## Input

| Term | Meaning |
|---|---|
| Held, pressed | The buttons down this frame, and those newly down this frame. |
| Action | What a button means after the button configuration is applied (`input_remap`). The match code tests actions; the notes call them by their default buttons. |
| Tap, hold | A short press of A or B (the weak grapple or strike) and a long one (the strong). |
| Mash | Repeated presses of any of A, B, L and R, which shorten an escape time. |
| Stick | The control stick. It does not walk the wrestler; pushed past a threshold it is the taunt input. |

## Moves and animation

| Term | Meaning |
|---|---|
| Move | One attack with its data: a strike, a grapple move, a hold. Identified by its number in the move set. |
| Move set | A wrestler's table of moves, loaded for each slot when the match starts. |
| Move record | One entry of a move set: damage, the spirit each side gains, body regions, flags. 36 bytes in No Mercy; 24 packed bytes in World Tour's files. |
| Generic move | A move from a table shared by all wrestlers, used in place of the wrestler's own move set (weapon attacks, among others). |
| Animation id | The archive file number of an animation. Differs between games even for identical animations. |
| Animation code | In No Mercy, the value a move holds for its animation; a table turns it into the animation id. |
| Animation player | The part of the record that plays one animation and counts the frames left. |
| Frame event | Something an animation triggers on a given frame: a sound, a hand shape, a rope shake. |
| Active window | The frames of an animation during which it can hit. |
| Posing | Turning an animation frame into joint positions (`model_animate`). It can move the wrestler when a new animation starts. |
| Tag (animation) | Andrew's hand-written description of an animation, kept in `anim_tags.json`. Not a tag-team term. |

## Damage, spirit and chance

| Term | Meaning |
|---|---|
| Health | The value damage is taken from. |
| `health_max` | The most health can recover to; it falls with damage too (No Mercy). |
| `health_eff` | The health a check reads: health, or `health_max` in finisher mode (No Mercy). |
| Body region | One of the parts of the body that take damage separately (five in No Mercy). Its condition changes damage and, for the legs, walking speed. |
| Spirit | The meter on screen, 0 to 100. The WWF games call it the attitude meter. |
| SPECIAL | The timed mode a wrestler enters when spirit reaches 100. |
| Finisher mode | In No Mercy, the timed mode after a taunt while SPECIAL: more damage, and the finisher is available. |
| Attribute record, `attrs` | The per-wrestler stats: strength and defence by region, recovery, AI personality. The first-generation notes call it the header. |
| Trait | A per-wrestler value or bit in the attribute record that changes behaviour, such as an AI personality level. |
| `chance_roll` | The function that turns a stat into a chance and rolls it. |
| Kind | The number passed to `chance_roll` that picks which table and stat to use. Numbered separately in each game. |
| Per mille (‰) | Out of 1000, the unit of every chance. `chance_check(n)` succeeds (n + 1) times in 1000. |
| `rng_match`, `rng_main` | The two random number generators. `rng_main` is also called from the idle thread, so in the original its sequence depends on spare CPU time; without that call it follows from its starting value and the inputs. |
| Escape time | The frames a wrestler stays pinned, held or down before getting out (`escape_time` in No Mercy), from health, spirit and recent damage. |

## How a match ends

| Term | Meaning |
|---|---|
| Fall | One decision inside a match: a pin, a submission, a TKO, a count-out. A match can need more than one. |
| End flags | In No Mercy, the bits in a wrestler's record that say how it just lost. |
| Result code | What `match_end` records for a fall: who won and how. |
| Rule words | `g_match_type` and `g_match_rules`: the match type and options as bit sets, written by the menus and read by the match. |
| Count-out | The referee's count against wrestlers outside the ring. |

## The CPU opponent

| Term | Meaning |
|---|---|
| AI block | The CPU's per-slot working data: its mode, the buttons it presses this frame, and what it perceives. |
| AI mode | What the CPU is doing, as a number that indexes the mode table. Mode 0 chooses the next mode. |
| Situation | In No Mercy, a class the AI assigns to a wrestler from its state (lying, running, in a hold ...). |
| Where-class | In No Mercy, a value built from both wrestlers' locations that picks which decider runs. |
| Decider | In No Mercy, a function (`ai_decide_*`) that picks the next mode for one where-class or situation. |
| Weighted table | A table of modes with cumulative chances that a decider hands to `ai_pick_mode_weighted`. |
| Level, skill | The CPU difficulty setting, and the number derived from it that sets how blurred the CPU's readings are. |
| Perception | The CPU's blurred copy of health, spirit and distances. |

## The ROM and the code

| Term | Meaning |
|---|---|
| Main segment | The code and data always loaded, at `0x80000400`: the engine. |
| Overlay | A block of code loaded on demand. Overlays share address ranges, so an address alone does not name a function. Lettered `ovl_a`, `ovl_b` ... in table order. |
| Match overlay | The overlay that holds the match code. `ovl_b`, `ovl_d` or `ovl_e` depending on the game. |
| Archive | The numbered file archive that holds nearly all of a game's data. |
| RDRAM | The console's main memory. Addresses in the notes are RDRAM addresses (`0x80...`). |
| libultra | Nintendo's system library, linked into the main segment. |

## The project

| Term | Meaning |
|---|---|
| Decompilation | The translation of the game's machine code into readable C++ that behaves the same, frame for frame. Not a matching decompilation: it is not compiled back and compared with the ROM. |
| Port | A future reimplementation built from the decompilation, in another repository. Also a controller port. Never used for the decompiled code. |
| Tree | One game's decompiled source, `games/<game>/src/`. |
| `// N64` tag | The comment on a decompiled function's first line that gives its original address. |
| Undecompiled stop | A call to `NM_UNDECOMPILED` (or `RV_`, `WT_`, `WM_`, `VP_`) on a path not translated yet. It stops the program and names the spot. |
| Host | Whatever runs the decompiled code. A host call is a function the code leaves to it: drawing, sound, the HUD, reading the ROM. A host variable is a global the code owns as an ordinary variable. |
| RDRAM image | The copy of the console's memory, in N64 byte order, that the decompiled code reads with `mem_*()` for everything that is not a host variable. |
| Symbol files | `games/<game>/symbols/`: the one place a name, address, type or description is kept. Headers are generated from them. |
| Status | How sure a symbol's name and description are: `confirmed`, `likely` or `guess`. |
| Basis | What a name or value rests on (`name_basis`, `basis`): the code, a recording, a tag, another game. |
| Carried-over name | A name given to a function because a matcher paired it with a named function in another game (`from_<game>.toml`). Unchecked until read in its own game's code. |
| Pair (functions) | A link between a function and its counterpart in another game, with the method and a status. |
| Concordance | The generated table that puts the same function, state, AI mode or global of the five games in one row. |
| By difference | How the later trees were written: each function paired with its counterpart in an earlier tree, then written against its own game's machine code. |
| Recomp | jessetbh's N64Recomp builds of these games, used early on for debugging and for the first function tables. |
| Replay, segment | A decomp-dj recording of controller inputs from power-on, from which a match state can be rebuilt. A segment is one link in the tree; one tagged `poked` also writes RAM to set a situation up. |
| Parity | Agreement between the decompiled code and the game on the recorded regions of memory, frame by frame. |
| Region | A range of memory a recording holds (`regions.toml`), with the rule for comparing it. Also a body region (above). |
| Provenance | The records of how a tree was made: batch plans, per-function logs, audits. Not needed to read the code. |
| Batch | A group of functions decompiled and audited together. |
| Viewer | The locally built page that previews models and animations (`tools/rom/*_models.py viewer`). |
