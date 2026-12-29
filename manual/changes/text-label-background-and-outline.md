---
title: Set transparency and outline for native text labels
category: feature
release: 0.3.0
targets:
- type: key
  id: TextLabelBackgroundTransparency
  effect: added
- type: key
  id: TextLabelOutline
  effect: added
credit: [ZivDero, CCHyper]
---

`TextLabelBackgroundTransparency=50` under `[Options]` in `sun.ini` blends the `TextBackgroundColor` fill behind the message list and the edit line over the battlefield; `0` keeps the solid fill and `100` removes it. `TextLabelOutline=no` removes the black outline from those labels. Both settings are local and leave message delivery and text unchanged.
