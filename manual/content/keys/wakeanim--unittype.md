---
key: WakeAnim
scope: unittype
label: Vehicle moving wake animation
summary: The animation a moving drive vehicle leaves on water in place of the global Wake animation.
see_also: [Wake, WakeAnimRate, IdleWakeAnim, HideWakeWhenCloaked]
when_omitted:
  kind: inherited
  note: The vehicle uses the global Wake animation from [AudioVisual].
---

```ini title="art.ini"
[MYHOVERCRAFT] ; the Image ID of a drive vehicle
WakeAnim=MYWAKE
WakeAnimRate=6
```

`WakeAnim` replaces the global [`Wake`](/keys/wake/) animation for this vehicle's moving water trail. The vehicle lays it at its position every [`WakeAnimRate`](/keys/wakeanimrate/) game frames while it is actually moving on open water, is not on a bridge, and its type does not set [`Underwater=yes`](/keys/underwater/). A vehicle that has a destination but is stalled, so that its speed is zero and it is not turning, lays no moving wake.

Only a vehicle moved by the drive locomotor uses this key; hover and levitate objects keep the global `Wake` and ten-frame interval. If the key is omitted, empty, or `none`, the vehicle uses the global `Wake`. If that is also unset, it lays no moving wake. Setting this key changes no other wake: splashes, breaking ice, and sinking ships still use the global `Wake`.

While the vehicle is stationary on water, [`IdleWakeAnim`](/keys/idlewakeanim/) may attach a separate animation. [`HideWakeWhenCloaked`](/keys/hidewakewhencloaked/) decides whether a fully cloaked vehicle lays `WakeAnim`.
