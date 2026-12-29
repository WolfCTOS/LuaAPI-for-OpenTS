---
key: IdleWakeAnim
scope: unittype
label: Vehicle idle wake animation
summary: The animation attached to a stationary drive vehicle on open water.
see_also: [WakeAnim, WakeAnimRate, HideWakeWhenCloaked, Wake]
when_omitted:
  kind: value
  value: none
---

```ini title="art.ini"
[MYHOVERCRAFT] ; the Image ID of a drive vehicle
WakeAnim=MYWAKE
IdleWakeAnim=MYWAKEIDLE
HideWakeWhenCloaked=yes
```

A drive vehicle with `IdleWakeAnim` set owns one attached animation while it is active on open water and not on a bridge. The animation follows the vehicle and repeats until it is removed. Only the drive locomotor uses this key, and only the vehicle type's `art.ini` section is read.

The idle wake is visible only while the vehicle is stationary. It is hidden while the vehicle is turning in place or moving with a positive speed, and hidden while the vehicle is fully cloaked when [`HideWakeWhenCloaked`](/keys/hidewakewhencloaked/) is `yes`. A vehicle that has a destination but is stalled is stationary: it lays no moving wake and shows its idle wake instead. When the vehicle leaves the water, drives onto a bridge, is limboed, or is destroyed, its idle wake is removed.

The animation type's own [`LoopCount`](/keys/loopcount/) does not limit the idle wake. If the key is omitted, empty, or `none`, the vehicle has no idle wake.
