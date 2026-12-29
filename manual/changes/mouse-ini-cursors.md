---
title: Configure mouse cursors in MOUSE.INI
category: feature
release: 0.3.0
targets:
- type: format
  id: mouse-ini
  effect: added
credit: [ZivDero]
---

The frames, animation rate and hotspot of every mouse cursor can now be set in an optional `MOUSE.INI`, using Vinifera's `[MouseTypes]` section and field order. Each cursor has normal and small frame ranges with their own counts and rates, numeric or named hotspots, and `SmallFrameCount=0` turns off the small variant. Omitted cursors keep their stock settings, and ranges are checked against `MOUSE.SHP`. See [MOUSE.INI](/formats/mouse-ini/).
