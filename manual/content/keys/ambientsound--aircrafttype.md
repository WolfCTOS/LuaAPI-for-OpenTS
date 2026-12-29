---
key: AmbientSound
scope: aircrafttype
label: Ambient sound
when_omitted:
  kind: value
  value: none
---

```ini title="rules.ini"
[MYUNIT] ; any object type registered in its type list
AmbientSound=MY_LOOP ; a sound ID registered in SOUND.INI
```

`AmbientSound=` names the sound that follows every object of this type while it is active in the world. The object gets the sound when it first becomes active, and the sound is re-aimed at the object's center as it moves. A value that names no registered sound leaves the object silent.

A looping sound plays while the object is in range of the view and starts again when it comes back into range. A sound that does not loop is attempted once, at the first update, so it is heard only if the object is in range then. A sound already attached to the object, such as one restored from a saved game, is not replaced by the type's sound.

Placing the object in limbo or deleting it stops and releases the sound. An object that re-enters the world gets the type's sound again on its next update. A saved game keeps the attachment and does not duplicate it on loading.
