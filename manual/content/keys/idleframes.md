---
key: IdleFrames
summary: The number of frames in one facing's idle animation of a shape-drawn vehicle.
see_also: ["StartIdleFrame", "IdleRate", "WalkFrames", "StandingFrames", "Facings"]
when_omitted:
  kind: computed
  note: WalkFrames.
---

`IdleFrames` is the number of frames in each facing's idle animation run, and also the distance from one facing's run to the next. Set it in the vehicle's `art.ini` image section together with [`StartIdleFrame`](/keys/startidleframe/) when the idle artwork is not the walk artwork. When omitted, it takes the final [`WalkFrames`](/keys/walkframes/) value.

Idle animation requires [`IdleRate`](/keys/idlerate/) above `0` as well as this value above `0`. A value of `0` or less disables idle animation: the engine does not divide by it, and the vehicle falls back to its ordinary standing selection as if `IdleRate` were `0`: the standing frame, or the first walk frame when [`StandingFrames`](/keys/standingframes/) is `0`.

```ini title="art.ini"
[MYTANK] ; the Image ID of a shape-drawn UnitType
Facings=8
IdleRate=4
StartIdleFrame=96 ; frames 96-127, eight runs of 4
IdleFrames=4
```

A frame index outside the shape file draws nothing, the same as an out-of-range walk or standing frame.
