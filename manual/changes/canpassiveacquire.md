---
title: Disable passive target acquisition per techno type
category: feature
release: 0.3.0
targets:
- type: key
  id: CanPassiveAcquire
  effect: added
- type: system
  id: target-selection
  effect: changed
- type: format
  id: save-games
  effect: changed
credit: [ZivDero, CCHyper, tomsons26]
---

Set `CanPassiveAcquire=no` on a techno type in `rules.ini` to stop its objects from choosing targets automatically in the Move, Guard and Guard area missions. Explicit orders and retaliation are unchanged. The passive acquisition check also requires a primary weapon and excludes an engineer owned by a human player.

Saves from earlier builds are refused, as the saved type records and the game checksum include the new setting.

CCHyper and tomsons26 are credited for the Vinifera implementation this follows.
