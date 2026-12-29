---
title: Animate stationary shape-drawn vehicles with IdleRate
category: feature
release: 0.3.0
targets:
- type: key
  id: IdleRate
  effect: added
- type: key
  id: StartIdleFrame
  effect: added
- type: key
  id: IdleFrames
  effect: added
credit: [ZivDero, CCHyper, tomsons26]
---

A shape-drawn vehicle can now animate while it stands still when `IdleRate` is above `0` in its `rules.ini` section or `art.ini` image section; the `art.ini` value takes priority. `StartIdleFrame` and `IdleFrames` in the `art.ini` image section choose the idle frames, defaulting to `StartWalkFrame` and `WalkFrames`; a value of `IdleFrames` at or below `0` disables idle animation. Idle animation is off by default, and movement, firing and death frames keep priority over it, while voxel frame selection is unchanged. CCHyper and tomsons26 are credited for the Vinifera implementation this follows.
