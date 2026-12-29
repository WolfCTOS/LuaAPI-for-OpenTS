---
title: Stop, attach and detach ambient sounds with trigger actions
category: feature
release: 0.3.0
targets:
- type: action
  id: TACTION_STOP_SOUNDS_AT
  effect: added
- type: action
  id: TACTION_ATTACH_SOUND
  effect: added
- type: action
  id: TACTION_DETACH_SOUND
  effect: added
credit:
- ZivDero
---

Trigger action 137, Stop Sounds At, stops the placed sounds Play Sound Effect At started in the waypoint's cell. Trigger action 138, Attach Sound, attaches a sound to every active object bound to the trigger, and trigger action 139, Detach Sound, removes it. Attach Sound with sound -1 removes an existing sound, and an invalid sound changes nothing.

ZivDero is credited for the Vinifera actions these follow.
