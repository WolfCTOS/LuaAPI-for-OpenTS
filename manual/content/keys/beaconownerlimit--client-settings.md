---
key: BeaconOwnerLimit
scope: client-settings
label: Markers per beacon owner
summary: How many active beacons one owner may have before the oldest is replaced.
see_also: [Beacons, SkirmishBeacons, BeaconMatchLimit, BeaconLabelMaxBytes, BeaconChangesPerSecond, BeaconBurst]
when_omitted:
  kind: value
  value: "16"
---

`BeaconOwnerLimit` is the number of active markers one owner may keep. When the owner places another marker while already at the limit, the owner's oldest marker is replaced. Another owner's marker is never removed to make room.

The value is clamped to `1` through `64` when read. [Mission beacons](/systems/beacons/) describes the rest of the limits.
