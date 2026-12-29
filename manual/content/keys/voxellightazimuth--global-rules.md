---
key: VoxelLightAzimuth
scope: global-rules
label: Voxel light azimuth
summary: Horizontal direction of the light that shades voxel objects, in degrees.
see_also: [VoxelLightElevation, VoxelShadowOffset]
when_omitted:
  kind: value
  value: "0"
  note: A later rules file or map that omits this key keeps the current value. Starting another scenario resets it to the value the startup rules files give.
---

`VoxelLightAzimuth` sets the horizontal direction the light comes from when the game shades voxel objects, in degrees.

```ini title="rules.ini"
[AudioVisual]
VoxelLightAzimuth=0
```

`0`, the default, is the direction of the light the game always used. It is described as south, at the bottom-left of the screen, and increasing the value turns the light source counter-clockwise as seen from that direction. Values wrap through a full turn, so `360` gives the same direction as `0`. The value is not clamped.

The azimuth applies to every voxel object and voxel animation. It turns both the shading light and the direction shadows are cast. [`VoxelLightElevation`](/keys/voxellightelevation/) sets how high the light is and [`VoxelShadowOffset`](/keys/voxelshadowoffset/) sets how far a shadow is displaced from its object.

When the effective value changes, the game discards cached voxel images, so the next draw uses the new light direction. Lighting is presentation only: it does not change object coordinates or simulation randomness.
