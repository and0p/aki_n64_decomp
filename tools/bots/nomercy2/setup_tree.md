# No Mercy exhibition setup tree (step 2, built; historical)

The old `Default Rules` and v1 `Exhibition (P1 vs P2)` root segments have been removed after a
replay backup. The v1 child segments remain on disk.

> The implemented v1 tree. A category-first rewrite with a one-second minimum and buffer frames is
> built under its own root and documented in [`setup_tree_v2.md`](setup_tree_v2.md).

Planning document for the P1-vs-P2 exhibition. The interaction rows are in
[`interactions.md`](interactions.md). The new setup tree has been built; the old tree and all cases
are unchanged.

## Implementation status

- Built under the new root `Exhibition (P1 vs P2)`, id `f75f26ee-1072-4e52-af4f-80c6a209dc84`
  (2124 frames, tagged `match cfg-exhibition`; a TAS root from power-on, not a snapshot root).
- **32 setup nodes** are saved below it. The old `Default Rules` match and its 19 hubs are untouched.
- All new nodes were goal-checked while saved; the proposed parents above are the ones used.
- `floor-ramp` and `steps` are poked position setups; the old tree remains available for comparison.
- The builder is `newtree.py`; `refs` resolves the new root as `exhibition/...`.

The tree was built with the proposed parents. Setup-path totals after the root show that the nested
location branches are slower than the old flat hubs (for example `Both on Floor` 727 frames vs.
331, `Opponent on Apron` 365 vs. 163, `Holding Weapon` 1041 vs. 645). Those `appr.` parent edges
remain candidates for a later reparenting/measurement pass; this build preserves the approved tree
structure first. `Near Announce Table` was moved to a direct child of the match after review; its
path is now 399 frames, matching the old direct hub.

## Method

A **setup signature** is the state a group of interaction rows starts from:

- P1/P2 places (ring, apron, floor, raised table, ramp, steps, crowd wall)
- P1/P2 action state and state step
- flags that matter to the row (strong/rear/corner lock-up, held weapon, special/finisher mode,
  escape/pin/hold state)
- relative position where a row needs it (behind, in reach, at the ropes, near a feature)
- health/spirit/escape values where a row depends on them

I grouped the manifest's 111 rows by those signatures. A **setup node** is a signature that is worth
keeping as an intermediate segment. The tree is limited to one parent per node, as decomp-dj segments
are a tree. Rows that only need a transient action result (pin pair, a specific hold, a dive in
flight, a rope rebound, a finisher-ready modifier, a location-plus-lock-up) stay in the case unless
they are reused enough to become their own node.

The proposed tree is **fairly granular**: stable location and state signatures get nodes; transient
or action-result states do not. A node with no current direct row is still kept when it is a useful
location parent (for example `ring-floor`) or a current exhibition hub that future rows can use.

## Proposed node set and parents

`appr.` means the parent choice is provisional and should be measured before committing.

| Node | Parent | Direct row grouping / examples | Setup | Status |
|---|---|---|---|---|
| `ring-neutral` | match | `special.taunt-spirit` | clean | core (current Neutral) |
| `ring-grapple` | match | strikes, block/evade, timed counters, front grapple attempts, `run.start`, `turnbuckle.climb`, `apron.leave` | clean | core (current Grapple Range) |
| `ring-behind` | `ring-grapple` | `strike.behind`, `counter.behind`, `grapple.attempt.rear` | poke or reach behind | core |
| `ring-ropes` | `ring-grapple` | no direct row yet; current old rope-position hub | action | optional/legacy |
| `ring-dazed` | `ring-grapple` | `evade.dazed` | poke (state 0x32) | feature |
| `ring-corner` | `ring-grapple` | `strike.corner-slump`, `pull.corner`, `pull.corner-set`, `corner.set-top` | action + slump timer | core |
| `ring-down` | `ring-grapple` | `strike.down`, `grapple.attempt.ground`, `ground.cover-pin`, `ground.grapple`, `ground.pickup`, `ground.hit-while-down` | action + down timer | core |
| `ring-run-p1` | `ring-grapple` | `grapple.attempt.running`, `run.*`, `weapon.running-strike`, run+block/down variants | action | core (new) |
| `ring-run-p2` | `lockup-front-weak` appr. | `evade.runner` | action (whip) | optional/current Opponent Running |
| `ring-perch` | `ring-down` | `turnbuckle.taunt`, `turnbuckle.perch-attack`, `turnbuckle.dive` | action | core |
| `lockup-front-weak` | `ring-grapple` | `lockup.front.weak`, `lockup.switch`, `lockup.whip`, direction expansion | action | core (new) |
| `lockup-front-strong` | `ring-grapple` | `lockup.front.strong`, finisher variants | action | core (new) |
| `lockup-rear` | `ring-behind` | `lockup.rear`, `lockup.rear-lift-carry` | action | core (new) |
| `lockup-corner` | `ring-corner` | `lockup.corner`, `hold.corner-hang`, corner finisher variants | action | core (new) |
| `ring-hang` | `lockup-corner` appr. | `strike.hang`, `yank.down`, `corner.yank-down` | action (L flip) | core |
| `ring-apron` | `ring-grapple` appr. | `grapple.apron-pair` variant | action | core (current Opponent on Apron) |
| `apron-ring` | `ring-grapple` appr. | `strike.apron`, `grapple.apron-pair`, `lockup.across-ropes`, `turnbuckle.apron-climb`, `apron.enter-ring`, apron finisher | action | core (new) |
| `apron-both` | `ring-apron` appr. | `strike.apron`, `grapple.apron-pair`, `apron.grapple` | action | core (current Both on Apron) |
| `apron-floor` | `apron-both` | `strike.apron`, `apron.run-dive` | action | core (current Apron over Floor) |
| `floor-apron` | `apron-both` | `grapple.floor-to-apron` | action | feature |
| `ring-floor` | `ring-apron` | no direct row yet; location parent | action | core location parent (current Opponent on Floor) |
| `floor-ring` | `apron-ring` | `grapple.floor-to-ring`, `apron.enter-ring` | action | feature |
| `floor-both` | `ring-floor` appr. | `floor.grapple`; parent of barricade, ramp, steps and weapon nodes | action | core (current Both on Floor) |
| `floor-barricade` | `floor-both` appr. | `barricade.run-into` | action | feature (current Opponent at Barricade) |
| `floor-ramp` | `floor-both` appr. | `ramp.height` | action | feature |
| `steps` | `floor-both` appr. | `weapon.grab-steps` | action | feature |
| `table-near` | match | `table.climb`, `table.run-onto` | action | core (current Near Announce Table; separate from the floor branch) |
| `table-top` | `table-near` | `strike.raised-to-floor`, `table.break` | action | feature |
| `weapon-p1` | `floor-both` appr. | `counter.weapon`, weapon swing/throw/drop rows | action (crowd grab) | core (current Holding Weapon) |
| `weapon-p2` | `floor-both` appr. | `weapon.defender-drop` | action | feature |
| `special-p1` | `ring-grapple` | `special.ready` | poke | optional (current Special Ready) |
| `low-health-p2` | `ring-grapple` | no current direct row | poke | optional/legacy (current Low Health) |

Rows whose setup lists more than one place (`strike.apron`, `grapple.apron-pair`, for example) are
variants from each listed location node, not separate nodes. The poked branches in the current
easiest setup are the behind/corner/hang/down/perch states and the special/health states; under the
RNG policy we should replace gameplay-value pokes with RNG-state control where that is practical.

## Proposed tree

```text
Default Rules (clean P1 vs P2 match)
├─ ring-neutral
├─ ring-grapple
│  ├─ ring-behind
│  │  └─ lockup-rear
│  ├─ ring-ropes
│  ├─ ring-dazed
│  ├─ ring-corner
│  │  └─ lockup-corner
│  │     └─ ring-hang*
│  ├─ ring-down
│  │  └─ ring-perch
│  ├─ ring-run-p1
│  ├─ lockup-front-weak
│  │  └─ ring-run-p2*           (optional/current Opponent Running)
│  ├─ lockup-front-strong
│  ├─ ring-apron*
│  │  ├─ apron-both*
│  │  │  ├─ apron-floor
│  │  │  └─ floor-apron
│  │  └─ ring-floor
│  │     └─ floor-both*
│  │        ├─ floor-barricade*
│  │        ├─ floor-ramp*
│  │        ├─ steps*
│  │        ├─ weapon-p1*
│  │        └─ weapon-p2*
│  ├─ apron-ring*
│  │  └─ floor-ring
│  ├─ special-p1              (optional)
│  └─ low-health-p2            (optional/legacy)
├─ table-near
│  └─ table-top
└─ ...

* Parent is provisional; measure the alternatives before saving the tree.
```

`ring-neutral` and `ring-grapple` stay as siblings at the root. Making Grapple Range a child of
Neutral would add the neutral positions before walking in; the two are distinct exhibition states.

## Current hubs under the proposed tree

| Current hub | New node | Proposed action |
|---|---|---|
| Neutral | `ring-neutral` | keep at root |
| Grapple Range | `ring-grapple` | keep at root |
| Behind Opponent | `ring-behind` | reparent to `ring-grapple` |
| Opponent Down | `ring-down` | reparent to `ring-grapple` |
| Opponent Running | `ring-run-p2` | optional; reparent to `lockup-front-weak`; only one current row |
| Opponent at Ropes | `ring-ropes` | optional/legacy; no direct manifest row; the `evade.ropes` row was actually a dazed-opponent row and is now `evade.dazed` |
| Opponent in Corner | `ring-corner` | reparent to `ring-grapple` |
| On Turnbuckle | `ring-perch` | reparent to `ring-down` |
| Opponent on Apron | `ring-apron` | reparent to `ring-grapple` |
| Both on Apron | `apron-both` | reparent to `ring-apron` (measure against `apron-ring`) |
| Opponent on Floor | `ring-floor` | reparent to `ring-apron` |
| Apron over Floor | `apron-floor` | reparent to `apron-both` |
| Both on Floor | `floor-both` | reparent to `ring-floor` (measure against `apron-floor`) |
| Near Announce Table | `table-near` | move to a direct match child |
| Holding Weapon | `weapon-p1` | reparent to `floor-both` |
| Opponent at Barricade | `floor-barricade` | reparent to `floor-both` |
| Special Ready | `special-p1` | reparent to `ring-grapple`; optional |
| Low Health | `low-health-p2` | reparent to `ring-grapple`; optional/legacy |
| CPU vs CPU | — | remove from the exhibition tree |

New setup nodes that do not have a current hub:
`ring-dazed`, `ring-hang`, `ring-run-p1`, the four lock-up nodes, `apron-ring`, `floor-apron`,
`floor-ring`, `table-top`, `floor-ramp`, `steps`, `weapon-p2`.

## Setup signatures that stay case-local

I would not make separate nodes for these; they are transient results, modifiers, or one-off
combinations. The case can start from the nearest parent and perform the setup action itself.

| Signature | Why not a node | Use a parent |
|---|---|---|
| `ring-dive`, `ring-dive-p2` | in-flight, not a stable exhibition state | `ring-perch`, then the dive action in the case |
| pin pair (0x44/0x45, 0x4A/0x4B), pin at the ropes | action result; pin-specific rows start there only after a cover/move | `ring-down` and the cover/move |
| ground/corner hold, submission hold, rope-break hold | action result; hold record flags matter | `ring-down` or `lockup-corner` and the move |
| `ring-getup-p1` | one row (`strike.getup`); no natural common parent | `ring-down`/a knocked-down P1 case setup |
| `state 0x04 first 3 frames`, `both running` | transient frame window | `ring-grapple` or `ring-run-p1` and the run |
| `weapon-p1 + ring-down`, `weapon-p1 + ring-run-p1` | modifier combination | `weapon-p1` then the action |
| lock-up near table/barricade/feature | location modifier on a lock-up | `lockup-front-weak` plus `table-near`/`floor-barricade` |
| finisher-ready strong lock-up variants | flags78/finisher modifier | the relevant lock-up node plus a setup action/poke |
| crowd-wall / loose-object pickup states | action result or location variant | `floor-both`/`apron-ring` and the pickup |
| generic `apron` / `floor` signatures | not precise enough for a node | the specific location node |

## Parent choices to measure

The tree is a tree, so each state has one parent. These are the edges where the shorter route is not
obvious; I would build both candidates as dry runs and keep the cheaper one:

1. `ring-apron` and `apron-ring` under `ring-grapple` vs. as direct children of the match.
2. `apron-both` under `ring-apron` vs. under `apron-ring`.
3. `floor-both` under `ring-floor` vs. under `apron-floor`.
4. `ring-hang` under `lockup-corner` vs. under `ring-corner` with the lock-up in the child.
5. `ring-run-p2` under `lockup-front-weak` vs. `lockup-front-strong` (if kept).
6. `floor-barricade`, `floor-ramp`, `steps`, `weapon-p1` and `weapon-p2` under `floor-both` vs. as
   direct root branches. They are features with one/few rows; a direct shortcut may be worth it.

The frame cost should be measured from the existing clean match, not just from the immediate parent,
since the exhibition path includes the ancestor chain.

## Next implementation step

Build the candidate nodes as dry-run segments under the chosen parents, measure the parent edges
above, then write the interaction leaves. Keep the current tree as an archive until the replacement
nodes and their children exist. No current hub should be deleted while it still has children.
