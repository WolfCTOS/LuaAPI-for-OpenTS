---
key: SpawnsTiberiumScattered
scope: terraintype
label: Scattered placement
summary: Places Tiberium on random eligible cells within the spawn range instead of spreading outward ring by ring.
see_also: ["SpawnsTiberium", "SpawnsTiberiumRange", "SpawnsTiberiumCount", "SpawnsTiberiumStage", "system:tiberium"]
when_omitted:
  kind: value
  value: "no"
---

With `SpawnsTiberiumScattered=yes`, each trigger collects the eligible cells within [`SpawnsTiberiumRange`](/keys/spawnstiberiumrange/) and places Tiberium on cells chosen at random from that set, up to [`SpawnsTiberiumCount`](/keys/spawnstiberiumcount/). Each chosen cell starts at a stage from [`SpawnsTiberiumStage`](/keys/spawnstiberiumstage/). The object's own cell is excluded, and every placement passes the germination tests under [Spread](/systems/tiberium/#spread). [`SpawnsTiberiumStageFalloff`](/keys/spawnstiberiumstagefalloff/) has no effect in this mode.

With `SpawnsTiberiumScattered=no`, the object seeds its neighboring cells first and then continues outward through the radius-1 ring, the radius-2 ring, and so on, applying the stage falloff for each ring after the first. In this mode the spreader accelerates the normal spread process and needs an existing Tiberium patch to carry it outward.

All random choices use the scenario's random number generator. The setting applies only to a TerrainType that sets [`SpawnsTiberium=yes`](/keys/spawnstiberium/) and [`IsAnimated=yes`](/keys/isanimated/).

```ini title="rules.ini"
[MYTREE]                         ; example blossom tree
IsAnimated=yes
SpawnsTiberium=yes
SpawnsTiberiumRange=4
SpawnsTiberiumCount=3
SpawnsTiberiumScattered=yes  ; three random patches inside the four-cell radius
```
