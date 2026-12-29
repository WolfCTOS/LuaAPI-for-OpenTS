---
title: Queue aircraft and carryall move routes
category: feature
release: 0.3.0
targets:
- type: system
  id: aircraft-operations
  effect: changed
credit:
- NiTeMind
---

Holding the queue-move key while ordering an aircraft to move now adds the destination to its route instead of replacing the previous point. Each queued move clears the aircraft's attack target, and normal aircraft and carryalls fly from point to point without landing between them.

A carryall finishes its current pickup before following later queued points, and carries the vehicle along the remaining route.
