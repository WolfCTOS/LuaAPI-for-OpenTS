---
key: SpawnsTiberiumRange
scope: terraintype
label: Spawn range
summary: Maximum distance in cells from a Tiberium-spawning terrain object at which it seeds Tiberium.
see_also: ["SpawnsTiberium", "SpawnsTiberiumScattered", "SpawnsTiberiumCount", "system:tiberium"]
when_omitted:
  kind: value
  value: "1"
---

The range applies only to a TerrainType that sets [`SpawnsTiberium=yes`](/keys/spawnstiberium/). The engine clamps it to the inclusive range `0` to `32`. A value of `0` or less places no Tiberium, and a value above `32` acts as `32`.

With [`SpawnsTiberiumScattered=yes`](/keys/spawnstiberiumscattered/), the object chooses random eligible cells within this distance of itself, measured in cells as a circle: a cell at offset `dx,dy` is in range when `dx*dx + dy*dy` is at most the square of the setting. The object's own cell is never a target. With `SpawnsTiberiumScattered=no`, the object first seeds cells around itself, then spreads outward from Tiberium on the radius-1 ring, then the radius-2 ring, and so on up to this range. A ring is the square of cells at that distance, so a radius of `2` includes every cell up to two cells away in both axes.

Every target cell must pass the Tiberium germination tests described under [Spread](/systems/tiberium/#spread), including the test that rejects a cell with any overlay.

```ini title="rules.ini"
[MYTREE]                ; example blossom tree
IsAnimated=yes
SpawnsTiberium=yes
SpawnsTiberiumRange=3  ; seeds and spreads within three cells
```
