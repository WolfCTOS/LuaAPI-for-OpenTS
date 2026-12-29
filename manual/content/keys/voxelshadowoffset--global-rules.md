---
key: VoxelShadowOffset
scope: global-rules
label: Voxel shadow offset
summary: How far voxel shadows are displaced from their object.
see_also: [VoxelLightAzimuth, VoxelLightElevation]
when_omitted:
  kind: value
  value: "6"
  note: A later rules file or map that omits this key keeps the current value. Starting another scenario resets it to the value the startup rules files give.
---

`VoxelShadowOffset` sets how far a voxel object's shadow is shifted away from the object, along the direction opposite the light source.

```ini title="rules.ini"
[AudioVisual]
VoxelShadowOffset=6
```

`6` is the default and gives the shadow position the game always used. A positive value moves the shadow farther from the light source, a value of `0` keeps it under the object, and a negative value moves it toward the light source. The value is not clamped.

The displacement follows the horizontal part of the light direction set by [`VoxelLightAzimuth`](/keys/voxellightazimuth/) and [`VoxelLightElevation`](/keys/voxellightelevation/). When the effective value changes, the game discards cached voxel images, so the next draw uses the new shadow position. Lighting and shadows are presentation only: they do not change object coordinates or simulation randomness.
