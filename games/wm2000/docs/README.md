# WWF WrestleMania 2000: notes

WrestleMania 2000 has no system notes of its own yet. It is the first game of the second engine
generation and No Mercy is its sequel, so No Mercy's pages are the nearest description; nothing in
them is checked against this game except where the decompiled code or the line-up says so. The
differences found while decompiling are in each function's `// No Mercy:` header line in `../src/`
and in [`../provenance/decomp_log.md`](../provenance/decomp_log.md). The ROM, the overlay addresses,
the record sizes and the tree's conventions are in [`../README.md`](../README.md).

## Topics

The same list of topics heads every game's notes, so a subject is found the same way in each. [`engine_overview.md`](../../../docs/engine_overview.md) describes what the five games share and [`glossary.md`](../../../docs/glossary.md) defines the terms.

| Topic | Pages here | Same topic in No Mercy | Same topic in World Tour |
|---|---|---|---|
| The frame, input and random numbers | none yet | [`frame_loop.md`](../../nomercy/docs/frame_loop.md) | [`frame_loop.md`](../../worldtour/docs/frame_loop.md) |
| The wrestler record | none yet | [`README.md`](../../nomercy/docs/README.md) | [`match_state.md`](../../worldtour/docs/match_state.md) |
| States and AI modes, by number | [`states_and_modes.md`](states_and_modes.md) | [`state_graph.md`](../../nomercy/docs/state_graph.md) | [`states_and_modes.md`](../../worldtour/docs/states_and_modes.md), [`animation_states.md`](../../worldtour/docs/animation_states.md) |
| Standing, walking, running, in and out of the ring | none yet | [`movement.md`](../../nomercy/docs/movement.md) | [`movement.md`](../../worldtour/docs/movement.md), [`outside_ring.md`](../../worldtour/docs/outside_ring.md) |
| Strikes, blocks and counters | none yet | [`strikes.md`](../../nomercy/docs/strikes.md) | [`strikes.md`](../../worldtour/docs/strikes.md) |
| Grapples and grapple moves | none yet | [`grapples.md`](../../nomercy/docs/grapples.md) | [`grapples.md`](../../worldtour/docs/grapples.md) |
| Knockdowns, getting up, pins and holds | none yet | [`pins_and_holds.md`](../../nomercy/docs/pins_and_holds.md) | [`knockdown.md`](../../worldtour/docs/knockdown.md), [`match_end.md`](../../worldtour/docs/match_end.md) |
| Health, damage, spirit and the odds | none yet | [`damage_and_spirit.md`](../../nomercy/docs/damage_and_spirit.md) | [`body_parts.md`](../../worldtour/docs/body_parts.md), [`frame_loop.md`](../../worldtour/docs/frame_loop.md) |
| Match types, falls and how a match ends | none yet | [`match_rules.md`](../../nomercy/docs/match_rules.md) | [`match_end.md`](../../worldtour/docs/match_end.md), [`match_options.md`](../../worldtour/docs/match_options.md), [`tag_team.md`](../../worldtour/docs/tag_team.md) |
| Weapons and objects | none yet | [`objects_and_weapons.md`](../../nomercy/docs/objects_and_weapons.md) | [`outside_ring.md`](../../worldtour/docs/outside_ring.md) |
| The CPU opponent | none yet | [`ai.md`](../../nomercy/docs/ai.md) | [`ai.md`](../../worldtour/docs/ai.md) |
| Move sets and animation data | none yet | [`animation_data.md`](../../nomercy/docs/animation_data.md) | [`moves.md`](../../worldtour/docs/moves.md), [`animation_states.md`](../../worldtour/docs/animation_states.md) |
| Wrestler models | none yet | [`wrestler_models.md`](../../nomercy/docs/wrestler_models.md) | [`wrestler_models.md`](../../../docs/file_formats/wrestler_models.md) (the shared format) |
| Arenas | none yet |  | [`arena.md`](../../worldtour/docs/arena.md) |

## Pages

| Page | Contents |
|------|----------|
| [`states_and_modes.md`](states_and_modes.md) | every state and AI mode beside the No Mercy entry it lines up with (generated) |
