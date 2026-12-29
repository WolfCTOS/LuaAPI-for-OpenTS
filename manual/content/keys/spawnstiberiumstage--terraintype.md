---
key: SpawnsTiberiumStage
scope: terraintype
label: Spawn stage interval
summary: Inclusive minimum and maximum growth stage of Tiberium placed by a Tiberium-spawning terrain object.
see_also: ["SpawnsTiberium", "SpawnsTiberiumStageFalloff", "system:tiberium"]
when_omitted:
  kind: value
  value: "5,5"
---

The value holds one or two integers separated by a comma: the minimum stage and the maximum stage. A single number sets both bounds to that number. If the first number is greater than the second, the engine swaps them. Bounds below `0` are treated as `0`, and bounds above `255` are treated as `255`. Each successful seeding picks a stage uniformly from the inclusive interval.

The stage is then clamped to the valid growth stages of the Tiberium type, from `0` to one less than its number of frames. A value above the last stage becomes the last stage, and a value below `0` becomes `0`.

For a non-scattered spreader, the first ring uses this interval directly. Cells on later rings use the stage after [`SpawnsTiberiumStageFalloff`](/keys/spawnstiberiumstagefalloff/) has been subtracted. A scattered spreader uses this interval without stage falloff.

The setting applies only to a TerrainType that sets [`SpawnsTiberium=yes`](/keys/spawnstiberium/) and [`IsAnimated=yes`](/keys/isanimated/).

```ini title="rules.ini"
[MYTREE]                    ; example blossom tree
IsAnimated=yes
SpawnsTiberium=yes
SpawnsTiberiumStage=3,8    ; seeds at a random stage from 3 through 8
```
