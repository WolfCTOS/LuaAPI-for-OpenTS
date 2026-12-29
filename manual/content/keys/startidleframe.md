---
key: StartIdleFrame
summary: The frame a shape-drawn vehicle's idle animation begins at.
see_also: ["IdleRate", "IdleFrames", "StartWalkFrame", "WalkFrames", "StandingFrames"]
when_omitted:
  kind: computed
  note: StartWalkFrame.
---

Set `StartIdleFrame` in the vehicle's `art.ini` image section to choose where its idle artwork begins. It is used only when [`IdleRate`](/keys/idlerate/) is above `0` and [`IdleFrames`](/keys/idleframes/) is above `0`.

The idle frame for the vehicle's current facing is:

`StartIdleFrame + facing × IdleFrames + (idle step count mod IdleFrames)`

Each facing therefore has its own run of `IdleFrames` frames, laid out from this start frame in the same order as the walk and standing runs. When the key is omitted it takes the final [`StartWalkFrame`](/keys/startwalkframe/), so setting `IdleRate` alone animates the walk runs while the vehicle stands still.

```ini title="art.ini"
[MYTANK] ; the Image ID of a shape-drawn UnitType
IdleRate=4
StartIdleFrame=0 ; one run of IdleFrames per facing, starting at frame 0
IdleFrames=8
```

A frame index outside the shape file draws nothing, the same as an out-of-range walk or standing frame.
