# WCW vs. nWo: World Tour: notes

World Tour is the first game of the series and the one the reverse engineering started on, so these
are the earliest and widest system notes. They were read from the code, with RAM checks where a page
says so, and are not written as differences from another game. The ROM, the overlay addresses and the
tree's layout are in [`../README.md`](../README.md).

## Topics

The same list of topics heads every game's notes, so a subject is found the same way in each. [`engine_overview.md`](../../../docs/engine_overview.md) describes what the five games share and [`glossary.md`](../../../docs/glossary.md) defines the terms.

| Topic | Pages here | Same topic in No Mercy |
|---|---|---|
| The frame, input and random numbers | [`frame_loop.md`](frame_loop.md) | [`frame_loop.md`](../../nomercy/docs/frame_loop.md) |
| The wrestler record | [`match_state.md`](match_state.md) | [`README.md`](../../nomercy/docs/README.md) |
| States and AI modes, by number | [`states_and_modes.md`](states_and_modes.md), [`animation_states.md`](animation_states.md) | [`state_graph.md`](../../nomercy/docs/state_graph.md) |
| Standing, walking, running, in and out of the ring | [`movement.md`](movement.md), [`outside_ring.md`](outside_ring.md) | [`movement.md`](../../nomercy/docs/movement.md) |
| Strikes, blocks and counters | [`strikes.md`](strikes.md) | [`strikes.md`](../../nomercy/docs/strikes.md) |
| Grapples and grapple moves | [`grapples.md`](grapples.md) | [`grapples.md`](../../nomercy/docs/grapples.md) |
| Knockdowns, getting up, pins and holds | [`knockdown.md`](knockdown.md), [`match_end.md`](match_end.md) | [`pins_and_holds.md`](../../nomercy/docs/pins_and_holds.md) |
| Health, damage, spirit and the odds | [`body_parts.md`](body_parts.md), [`frame_loop.md`](frame_loop.md) | [`damage_and_spirit.md`](../../nomercy/docs/damage_and_spirit.md) |
| Match types, falls and how a match ends | [`match_end.md`](match_end.md), [`match_options.md`](match_options.md), [`tag_team.md`](tag_team.md) | [`match_rules.md`](../../nomercy/docs/match_rules.md) |
| Weapons and objects | [`outside_ring.md`](outside_ring.md) | [`objects_and_weapons.md`](../../nomercy/docs/objects_and_weapons.md) |
| The CPU opponent | [`ai.md`](ai.md) | [`ai.md`](../../nomercy/docs/ai.md) |
| Move sets and animation data | [`moves.md`](moves.md), [`animation_states.md`](animation_states.md) | [`animation_data.md`](../../nomercy/docs/animation_data.md) |
| Wrestler models | [`wrestler_models.md`](../../../docs/file_formats/wrestler_models.md) (the shared format) | [`wrestler_models.md`](../../nomercy/docs/wrestler_models.md) |
| Arenas | [`arena.md`](arena.md) |  |

## Pages

| Page | Contents |
|------|----------|
| [`frame_loop.md`](frame_loop.md) | the frame loop, input and the button configuration, the two random number generators, the chance tables |
| [`match_state.md`](match_state.md) | the match clock and the wrestler array in RAM, the field map, nine RAM snapshots |
| [`states_and_modes.md`](states_and_modes.md) | every state and AI mode beside the Revenge entry it lines up with (generated) |
| [`animation_states.md`](animation_states.md) | which states play which of the generic animations 2901-3027, and where the partner stands in two-wrestler animations |
| [`movement.md`](movement.md) | directions, standing and walking, walk speed, dazed states, running, rope rebounds, the whip, ring bounds, wrestlers pushing apart |
| [`outside_ring.md`](outside_ring.md) | climbing in and out, weapons from the crowd, the turnbuckle and the dive |
| [`strikes.md`](strikes.md) | starting a strike, the hit test, what happens on a hit, blocking and block counters |
| [`grapples.md`](grapples.md) | the two grapple states, the input window, the defender's side, double teams, playing the move, reversals, carries, the test of strength |
| [`knockdown.md`](knockdown.md) | where a wrestler goes after a move, lying down, getting up, the corner slump, acting on a downed opponent |
| [`body_parts.md`](body_parts.md) | body-part damage: the values, how parts get hurt and what a hurt part changes |
| [`match_end.md`](match_end.md) | the rule switches, pinfall and the referee, submission, TKO, count-out and time limit, recording the result |
| [`match_options.md`](match_options.md) | match modes and options seen in code and in RAM |
| [`tag_team.md`](tag_team.md) | who is legal, making a tag, the partner coming in, the AI |
| [`ai.md`](ai.md) | the AI block, difficulty, perception, the per-frame decision, the modes, learning |
| [`moves.md`](moves.md) | move sets and their files, the move record, the animation lookup, what the move fields do, the archive loader |
| [`arena.md`](arena.md) | the ring, the ropes and how they deflect, the crowd and entrance, collision |
| [`ida_database.md`](ida_database.md) | how the IDA database for this game is built |
| `anim_tags.json` | Andrew's hand tags for the generic animations 2901-3027 |
