---
title: Offer cumulative bridge health and configurable bridge armor
category: feature
release: 0.3.0
targets:
- type: key
  id: UseBridgeHealth
  effect: added
- type: key
  id: BridgeArmor
  effect: added
- type: key
  id: BridgeStrength
  effect: changed
- type: system
  id: warheads
  effect: changed
- type: format
  id: save-games
  effect: changed
credit:
- OpenTS contributors
---

Set `UseBridgeHealth=yes` in `[CombatDamage]` of `rules.ini` so each bridge section accumulates blast damage and one bridge state gives way when it reaches `BridgeStrength`. `BridgeArmor=` names an optional armor class for those hits. An engineer at a bridge repair hut clears the counters of the connected bridge, and each section's counter is saved and checksummed. Omitting `UseBridgeHealth` keeps the random `BridgeStrength` roll and the ion cannon's exemption.
