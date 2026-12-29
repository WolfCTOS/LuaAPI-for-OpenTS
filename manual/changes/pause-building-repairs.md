---
title: Pause structure repairs when funds run out
category: feature
release: 0.3.0
targets:
- type: key
  id: PauseRepairs
  effect: added
- type: system
  id: repair
  effect: changed
- type: system
  id: network-packet-validation
  effect: changed
- type: format
  id: save-games
  effect: changed
credit:
- ZivDero
---

Set `PauseRepairs=yes` under `[Options]` in `sun.ini`, or tick Pause Repairs in the game controls dialog, to keep a structure's repair request when the owner cannot pay for its next step. The repair spends nothing while unaffordable, shows a stationary wrench while paused, and continues when the owner can pay. The default, `PauseRepairs=no`, ends the repair on that step as before.
