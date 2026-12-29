---
key: VoxelLightElevation
scope: global-rules
label: Voxel light elevation
summary: Vertical angle of the light that shades voxel objects, in degrees.
see_also: [VoxelLightAzimuth, VoxelShadowOffset]
when_omitted:
  kind: value
  value: "45"
  note: A later rules file or map that omits this key keeps the current value. Starting another scenario resets it to the value the startup rules files give.
---

`VoxelLightElevation` sets how high the light sits above the horizontal plane when the game shades voxel objects, in degrees.

```ini title="rules.ini"
[AudioVisual]
VoxelLightElevation=45
```

`0` places the light level with the ground, `45`, the default, is the angle of the light the game always used, and `90` places it directly overhead. A negative value places the light below the ground. The value is not clamped.

The elevation tilts the light source around the horizontal axis set by [`VoxelLightAzimuth`](/keys/voxellightazimuth/), and also sets the tilt used to build the voxel light-direction table. [`VoxelShadowOffset`](/keys/voxelshadowoffset/) scales the shadow displacement; at `90` the horizontal part of the light vector is near zero, so the shadow stays under the object.

When the effective value changes, the game discards cached voxel images, so the next draw uses the new light direction. Lighting is presentation only: it does not change object coordinates or simulation randomness.
