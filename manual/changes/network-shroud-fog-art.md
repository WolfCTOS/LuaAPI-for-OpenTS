---
title: Refuse network peers whose shroud and fog art differs
category: fix
release: 0.3.0
targets:
- type: system
  id: map-visibility
  effect: changed
- type: system
  id: network-packet-validation
  effect: changed
credit:
- ZivDero
---

In a network game, a peer whose `SHROUD.SHP` or `FOG.SHP` differs from the others is now refused before the game starts or a saved game resumes. The check covers LAN games, games started through `SPAWN.INI` or a launch request, and network save loads, observers included. A peer whose game does not support the check is also refused. The comparison uses the effective art from the normal file search, so a loose file overrides an archive copy. Peers with the same transparent masks pass, and the check does not protect against modified executables. Campaign and skirmish games do not run the check.
