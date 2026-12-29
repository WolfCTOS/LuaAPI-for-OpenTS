---
title: Choose a campaign's loading art independently of its CD value
category: feature
release: 0.3.0
targets:
- type: key
  id: Side
  scope: campaign
  effect: added
credit:
- ZivDero
---

A campaign can choose its loading-screen artwork with `Side=` in its section of `BATTLE.INI`, independently of `CD=`. `Side=0` shows the first side's artwork and `Side=1` the second side's. Without the key, or with `Side=-1`, the loading screen keeps its existing selection from `CD=` and, when `CD=` is above `1`, from `Scenario=`. Any other value, or a selected picture that is missing, falls back to the first side's artwork.

The key changes only the loading screen. It does not change the mission's country, speech, interface side, or the campaign's introduction movie.
