---
title: Set Tiberium spread and growth work limits
category: feature
release: 0.3.0
targets:
- type: system
  id: tiberium
  effect: changed
- type: key
  id: SpreadLimit
  effect: added
- type: key
  id: GrowthLimit
  effect: added
credit: [OpenTS contributors]
---

`SpreadLimit` and `GrowthLimit` in a Tiberium type's `rules.ini` section set the most work one spread pass and one growth pass may do. They default to 25 and 50, so an unedited rules file keeps the earlier behavior. Each key affects only its own pass.
