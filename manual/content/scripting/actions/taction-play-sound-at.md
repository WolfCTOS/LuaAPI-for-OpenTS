---
type: action
id: TACTION_PLAY_SOUND_AT
title: Play Sound Effect At...
summary: Plays a sound effect at the waypoint the action names, attaching it to a building or terrain there and keeping an endless loop playing.
caveats:
  - The sound is a [placed sound](/systems/sound-effects/#placed-sounds), so it fades and pans with the position of the waypoint, or of the object it is attached to, relative to the view.
  - A sound that is not an endless loop plays only if its place is in range when the action runs. It is not started later, and it is not restarted after it ends or fades out.
related:
  - type: action
    id: TACTION_PLAY_SOUND
  - type: action
    id: TACTION_PLAY_SOUND_RANDOM
---

## Where the sound plays

The action looks in the waypoint's cell. A building in the cell takes the sound. If the cell has no building, terrain in the cell takes it. If the cell has neither, the sound stays at the waypoint's coordinate. An attached sound follows the center of its building or terrain.

A sound attached to a building or terrain ends when that object is removed, such as when the building is destroyed. A loop fixed at a coordinate stays until the scenario ends. When the mission ends, every sound the scenario started with this action is stopped and freed; movie, interface and EVA audio continue.

## An endless loop stays at its place

A sound is an endless loop when its section has `LOOP` in [`Control`](/keys/control/) and sets [`Loop=0`](/keys/loop/). A loop with a `Loop=` count behaves like any other sound.

While the place is out of range, the loop is silent. Each time the place comes back into range, the loop starts again without its attack sample. The sound's [`Range`](/keys/range/#scope-sounds) in `SOUND.INI` sets how far it carries.

An attached loop is kept in a [save game](/formats/save-games/) with its object, and a loop fixed at a coordinate is kept with its position. After a load, the loop starts again without its attack sample when its place is in range.

Coordinate sounds share 200 entries: every endless loop placed at a coordinate, and every other coordinate sound while it is still playing. While all 200 are held, a new coordinate sound plays nothing. Attached sounds share a table of 256 objects, with one sound per object; a new sound on the same object replaces the one already there, and when the table is full no sound is attached.
