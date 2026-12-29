---
title: Hide saves from other playthroughs in the in-game load list
category: fix
release: 0.3.0
targets:
- type: format
  id: save-games
  effect: changed
credit:
- ZivDero
---

The in-game save list used to offer saves from other playthroughs. While a mission runs, it now shows only saves from the current run, and a direct load of a save from another run, or a save with a missing or malformed identity, is refused. Restarting a mission or moving to the next campaign mission keeps the run's identity.

A compatible save without an identity can still be loaded from the main menu. A successful load starts a new identified run for later saves, and the original save remains available only from the main menu.
