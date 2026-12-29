---
title: Restrict a tile set to specific Tiberium types
category: feature
release: 0.3.0
targets:
- type: key
  id: AllowedTiberiums
  effect: added
- type: system
  id: tiberium
  effect: changed
credit:
- NiTeMind
---

A tile set can now limit new Tiberium to the types named by `AllowedTiberiums=`. An empty or omitted list adds no restriction. `AllowTiberium=` and all other placement checks still apply, and a listed type starts only when they pass. Saves from builds without the new tile-set field are refused because the save layout and game checksum changed.
