---
title: Configure terrain Tiberium spreaders
category: feature
release: 0.3.0
targets:
- type: key
  id: SpawnsTiberiumRange
  effect: added
- type: key
  id: SpawnsTiberiumStage
  effect: added
- type: key
  id: SpawnsTiberiumStageFalloff
  effect: added
- type: key
  id: SpawnsTiberiumCount
  effect: added
- type: key
  id: SpawnsTiberiumScattered
  effect: added
- type: system
  id: tiberium
  effect: changed
credit: [ZivDero]
---

A TerrainType with `SpawnsTiberium=yes` now sets how much Tiberium its animated object seeds when the animation reaches its middle frame. The new keys are `SpawnsTiberiumRange`, `SpawnsTiberiumStage`, `SpawnsTiberiumStageFalloff`, `SpawnsTiberiumCount` and `SpawnsTiberiumScattered`.

A non-scattered spreader seeds its neighbors first and then spreads outward through successive rings up to its range, with the stage falling off on later rings. A scattered spreader picks random eligible cells inside its range instead. All random choices use the scenario's synchronized random number generator. With the keys omitted, the object places stage 5 Tiberium in one neighboring cell as before.

ZivDero is credited for the Vinifera spreader customization this follows.
