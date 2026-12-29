---
title: Configure Tiberium overlays without an Image preset
category: feature
release: 0.3.0
targets:
- type: key
  id: Overlay
  effect: added
- type: key
  id: Variety
  effect: added
- type: key
  id: UseSlopes
  effect: added
credit: [ZivDero]
---

`Overlay=`, `Variety=` and `UseSlopes=` in a Tiberium type's `rules.ini` section set the first overlay, the number of flat overlay variants and whether eight slope overlays follow. They override the values of `Image=`, and a type can use them without `Image=`. Every type keeps its twelve growth stages and its `Value=`. The feature and its keys follow Vinifera.
