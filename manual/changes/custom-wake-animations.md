---
title: Configure moving and idle wake animations
category: feature
release: 0.3.0
targets:
- type: key
  id: WakeAnim
  effect: added
- type: key
  id: WakeAnimRate
  effect: added
- type: key
  id: IdleWakeAnim
  effect: added
- type: key
  id: HideWakeWhenCloaked
  effect: added
- type: format
  id: save-games
  effect: changed
credit: [ZivDero, CCHyper]
---

A drive vehicle can now customize its water wakes from its `art.ini` section. `WakeAnim` replaces the moving wake animation and `WakeAnimRate` changes its interval from the default ten game frames. A rate of zero or less falls back to ten, and an omitted `WakeAnim` falls back to the global `Wake`.

`IdleWakeAnim` attaches one looping animation to a vehicle resting on open water. A stalled vehicle with a destination counts as stationary: it shows the idle wake and creates no moving wake. The idle wake is hidden while the vehicle moves or is fully cloaked when `HideWakeWhenCloaked=yes`, and is removed when the vehicle leaves the water, is limboed, or is destroyed. One unit never carries more than one idle wake.

Without these keys, existing vehicles keep the current moving wake and ten-frame interval. Units on land, on bridges, and with `Underwater=yes` still get no wake.
