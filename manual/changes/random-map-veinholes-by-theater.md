---
title: Configure random-map veinholes per theater
category: feature
release: 0.3.0
targets:
- type: key
  id: IsGenerateVeinholesInRMG
  effect: added
- type: system
  id: map-generation
  effect: changed
credit:
- ZivDero
---

Each theater's section in `rules.ini` can now set `IsGenerateVeinholesInRMG` to choose whether the random map generator plants veinholes in that theater. With the key omitted, TEMPERATE and other non-arctic theaters generate veinholes and SNOW and other arctic theaters do not, as before. Setting `IsGenerateVeinholesInRMG=yes` in the snow theater lets generated snow maps place veinholes.
