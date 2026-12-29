---
title: Draw electric bolt weapons
category: feature
release: 0.3.0
targets:
- type: key
  id: IsElectricBolt
  effect: added
- type: key
  id: EBoltColor1
  effect: added
- type: key
  id: EBoltColor2
  effect: added
- type: key
  id: EBoltColor3
  effect: added
- type: key
  id: EBoltSegmentCount
  effect: added
- type: key
  id: EBoltLifetime
  effect: added
- type: key
  id: EBoltIterations
  effect: added
- type: key
  id: EBoltDeviation
  effect: added
credit: [tomsons26, CCHyper, ZivDero]
---

A WeaponType section in `rules.ini` can set `IsElectricBolt=yes` to draw a jagged bolt of three colored lines from the firing point to the target instead of a laser beam. `EBoltColor1`, `EBoltColor2`, `EBoltColor3`, `EBoltSegmentCount`, `EBoltLifetime`, `EBoltIterations` and `EBoltDeviation` control its appearance and lifetime, up to 60 frames. The bolt is drawing only; the weapon's projectile, ammunition and damage are unchanged.
