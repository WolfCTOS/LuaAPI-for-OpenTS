---
title: Track airborne objects for explosions and target searches
category: fix
release: 0.3.0
targets:
- type: system
  id: warheads
  effect: changed
- type: system
  id: target-selection
  effect: changed
credit:
- ZivDero
---

A vehicle with the jumpjet locomotor now takes damage from an explosion above the ground, and explosions find airborne objects through an index instead of scanning whole object lists. A carryall settled on the ground while holding cargo is also found by explosions and by nearby target searches, including enemy and allied healing scans, instead of being ignored. The index is rebuilt after loading a save, and each object is returned at most once.
