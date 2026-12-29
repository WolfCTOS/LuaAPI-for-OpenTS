---
title: Set the stages at which Tiberium spreads
category: feature
release: 0.3.0
targets:
- type: key
  id: MinSpreadStage
  effect: added
- type: key
  id: SpreadSpawnStage
  effect: added
- type: system
  id: tiberium
  effect: changed
- type: format
  id: save-games
  effect: changed
credit: [ZivDero]
---

`MinSpreadStage` in a Tiberium type's `rules.ini` section sets the lowest growth stage that can spread, and `SpreadSpawnStage` sets the growth stage of newly spread cells. Both default to `5`, so a type with neither key now spreads from stage 5 instead of stage 1 or 2 according to its slot, and new cells still start at stage 5.

`MinSpreadStage` values are kept between `1` and `11` and `SpreadSpawnStage` values between `0` and `11`. Saves from earlier builds are refused, as the saved type records and the game checksum include both settings.

ZivDero is credited for the Vinifera feature this follows.
