---
key: WakeAnimRate
scope: unittype
label: Vehicle moving wake interval
summary: The number of game frames between moving wake animations for a drive vehicle.
see_also: [WakeAnim, IdleWakeAnim, HideWakeWhenCloaked, Wake]
when_omitted:
  kind: value
  value: "10"
---

```ini title="art.ini"
[MYHOVERCRAFT] ; the Image ID of a drive vehicle
WakeAnim=MYWAKE
WakeAnimRate=6
```

`WakeAnimRate` sets how many game frames apart a drive vehicle lays its moving wake while it is actually moving on open water. The engine creates a wake when the game frame counter is divisible by the rate, so `WakeAnimRate=1` creates one every game frame and the default `10` creates one every tenth game frame. The interval also applies to the global [`Wake`](/keys/wake/) animation when [`WakeAnim`](/keys/wakeanim/) is omitted.

A value of `0` or less is replaced by `10` when the art section is read. Hover and levitate objects do not use this key and always use the ten-frame interval. The rate affects only moving wakes; it does not change when [`IdleWakeAnim`](/keys/idlewakeanim/) appears.
