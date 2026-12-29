---
title: Configure voxel lighting direction and shadow offset
category: feature
release: 0.3.0
targets:
- type: key
  id: VoxelLightAzimuth
  effect: added
- type: key
  id: VoxelLightElevation
  effect: added
- type: key
  id: VoxelShadowOffset
  effect: added
- type: format
  id: save-games
  effect: changed
credit: [NiTeMind, ZivDero]
---

`[AudioVisual]` in `rules.ini` now accepts `VoxelLightAzimuth` and `VoxelLightElevation` to set the direction of the light on voxel objects, and `VoxelShadowOffset` to set how far their shadows are displaced. With the defaults, `0`, `45` and `6`, voxel lighting and shadows match the fixed values used before.

Changing a setting discards cached voxel images so the new direction is drawn immediately, and starting another scenario resets the settings to the rules baseline unless its rules set them again. The three values are also stored with the rules in save games. ZivDero is credited for the Vinifera implementation this follows.
