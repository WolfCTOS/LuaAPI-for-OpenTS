---
title: Give object types an ambient sound
category: feature
release: 0.3.0
targets:
- type: key
  id: AmbientSound
  effect: added
- type: format
  id: save-games
  effect: changed
credit:
- ZivDero
---

`AmbientSound=` in an object type's `rules.ini` section gives every object of that type a sound that follows it while it is active in the world. Omitting the key leaves the object silent. The sound stops when the object enters limbo or is removed and is attached again when the object re-enters the world; a non-looping sound is attempted once.

Saves keep the attachment without duplicating it, and earlier saves are refused because the saved type records include the new setting.

ZivDero is credited for the Vinifera feature this follows.
