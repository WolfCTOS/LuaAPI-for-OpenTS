---
key: SpawnsTiberiumStageFalloff
scope: terraintype
label: Spawn stage falloff
summary: Growth stage subtracted for each ring beyond the first when a Tiberium-spawning terrain object spreads outward.
see_also: ["SpawnsTiberium", "SpawnsTiberiumStage", "SpawnsTiberiumScattered", "system:tiberium"]
when_omitted:
  kind: value
  value: "0"
---

The value is a floating-point number of growth stages lost per ring. Negative values are treated as `0`.

The setting applies only to a TerrainType that sets [`SpawnsTiberium=yes`](/keys/spawnstiberium/) and [`SpawnsTiberiumScattered=no`](/keys/spawnstiberiumscattered/). The object first seeds the cells directly around it at a stage from [`SpawnsTiberiumStage`](/keys/spawnstiberiumstage/). Tiberium on the radius-1 ring then spreads at a stage reduced by one falloff, Tiberium on the radius-2 ring at a stage reduced by two falloffs, and so on.

The chosen stage is computed as `random_stage - SpawnsTiberiumStageFalloff * ring`, where `ring` is the distance of the spreading cell from the object. The result is rounded down to a whole stage and then clamped to `0` through one less than the Tiberium type's frame count.

A scattered spreader ignores this setting and always uses the interval from `SpawnsTiberiumStage`.

```ini title="rules.ini"
[MYTREE]                         ; example blossom tree
IsAnimated=yes
SpawnsTiberium=yes
SpawnsTiberiumRange=3
SpawnsTiberiumStage=9,9
SpawnsTiberiumStageFalloff=2  ; seeds the first ring at 9, the next ring at 7
```
