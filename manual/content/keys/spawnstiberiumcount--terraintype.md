---
key: SpawnsTiberiumCount
scope: terraintype
label: Spawn count interval
summary: Inclusive minimum and maximum number of successful Tiberium placements made each time a terrain object seeds.
see_also: ["SpawnsTiberium", "SpawnsTiberiumRange", "SpawnsTiberiumScattered", "system:tiberium"]
when_omitted:
  kind: value
  value: "1,1"
---

The value holds one or two integers separated by a comma: the minimum count and the maximum count. A single number sets both bounds to that number. If the first number is greater than the second, the engine swaps them. Bounds below `0` are treated as `0`, and bounds above `4096` are treated as `4096`. The engine picks one count uniformly from the inclusive interval each time the object's animation reaches its middle frame.

Each successful placement of Tiberium counts toward the count. A ring or cell with no eligible neighbor places nothing and does not use up the count. A count of `0` places nothing. A scattered spreader places up to this many cells picked at random from the eligible cells in its range; a non-scattered spreader first spreads from its own cell and then from each outward ring in turn until it reaches the count or runs out of eligible cells.

The setting applies only to a TerrainType that sets [`SpawnsTiberium=yes`](/keys/spawnstiberium/) and [`IsAnimated=yes`](/keys/isanimated/).

```ini title="rules.ini"
[MYTREE]                 ; example blossom tree
IsAnimated=yes
SpawnsTiberium=yes
SpawnsTiberiumCount=2,4  ; places between two and four patches per trigger
```
