---
title: Queue and remove production in modifier-key batches
category: feature
release: 0.3.0
targets:
- type: system
  id: sidebar
  effect: changed
- type: system
  id: production
  effect: changed
- type: command
  id: fixed:batch-production
  effect: added
credit:
- ZivDero
---

Holding Shift while left-clicking a vehicle, infantry or aircraft cameo now sends five production orders instead of one, filling the queue as far as its limit and the type's build limit allow. Holding Ctrl while right-clicking removes up to five outstanding copies of that type, and holding Shift removes all of them. Removal takes queued copies first and the object in production last, carried in one synchronized event.
