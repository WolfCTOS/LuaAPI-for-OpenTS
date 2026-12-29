---
title: Choose loading-screen layouts by house, screen size and campaign map
category: feature
release: 0.3.0
targets:
- type: format
  id: ui-ini
  effect: changed
credit:
- ZivDero
- CCHyper
---

`UI.INI` can now give loading screens for any house and screen size in a `[LoadingScreens]` section. Each entry names a house index, a picture, a layout width and height, and optional singleplayer and multiplayer progress-text positions. The game picks the largest layout that fits the screen for the house being played, breaking ties with the local random generator, and centers it. Entries that do not parse are ignored and logged; a missing picture is skipped.

In campaign games, a matching `[LoadingScreens]` entry in the scenario file replaces the `UI.INI` choice. Non-campaign games ignore the map's section. `CustomLoadScreen` in the launch file still wins when its file is found, and houses with no usable entry keep the built-in artwork and progress-text positions.
