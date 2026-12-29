---
title: Attach Play Sound Effect At sounds to buildings or terrain
category: fix
release: 0.3.0
targets:
- type: action
  id: TACTION_PLAY_SOUND_AT
  effect: changed
- type: format
  id: save-games
  effect: changed
credit: [ZivDero]
---

Play Sound Effect At now attaches its sound to the building in the waypoint's cell, or to terrain in the cell when no building stands there. The sound follows that object and ends when the object is removed instead of staying at the cell. When the cell has neither, the sound stays at the waypoint coordinate.

At the end of a mission, the sounds the mission started are stopped and freed. Movie, interface and EVA audio continue.
