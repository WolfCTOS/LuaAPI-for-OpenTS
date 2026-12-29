---
key: IdleRate
summary: The number of game frames between steps of a shape-drawn vehicle's idle animation.
see_also: ["StartIdleFrame", "IdleFrames", "StartWalkFrame", "WalkFrames", "StandingFrames", "WalkRate"]
when_omitted:
  kind: value
  value: "0"
---

Above `0`, a shape-drawn vehicle that is standing still plays an idle animation. The value is the number of game frames each idle frame is held for: `IdleRate=1` advances on every game frame, larger values slow it down, and `0` or a negative value disables idle animation. Idle animation is off by default.

Set `IdleRate` in the object's `rules.ini` section or in its `art.ini` image section. The `art.ini` value is read after the `rules.ini` value and overrides it when present.

```ini title="rules.ini"
[MMCH]   ; a UnitType registered in [VehicleTypes]
IdleRate=4
```

```ini title="art.ini"
[MMCH]
IdleRate=2   ; overrides the rules.ini value
```

The idle frame counter advances once on each game frame whose number is a multiple of `IdleRate` while the vehicle is standing still and is not in motion. It pauses while the vehicle moves, keeps its value when the vehicle stops again, and is stored in saved games. It affects only the shape-drawn idle artwork; a voxel vehicle is still drawn by its voxel motion animation.

While the vehicle stands still, firing and death frames take priority over the idle animation, and a moving vehicle always shows its walk frames. The idle frame is selected from [`StartIdleFrame`](/keys/startidleframe/) and [`IdleFrames`](/keys/idleframes/), which default to [`StartWalkFrame`](/keys/startwalkframe/) and [`WalkFrames`](/keys/walkframes/). A non-positive `IdleFrames` disables idle animation even when `IdleRate` is above `0`, and the vehicle falls back to its ordinary standing selection: the standing frame, or the first walk frame when [`StandingFrames`](/keys/standingframes/) is `0`.
