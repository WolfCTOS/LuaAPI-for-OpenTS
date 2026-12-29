---
title: Show instructions and play music on the dropship loadout screen
category: feature
release: 0.3.0
targets:
- type: key
  id: StartingDropships
  effect: changed
- type: system
  id: music
  effect: changed
credit:
- ZivDero
---

The dropship loadout screen now tells the player to press Space to start the mission. It plays the `DSHPLOAD` theme if THEME.INI registers that track, and `MAPS` otherwise, and fades the track out when the screen closes.
