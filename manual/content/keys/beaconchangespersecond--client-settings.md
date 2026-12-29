---
key: BeaconChangesPerSecond
scope: client-settings
label: Beacon changes per second
summary: How quickly the beacon change budget refills.
see_also: [Beacons, SkirmishBeacons, BeaconOwnerLimit, BeaconMatchLimit, BeaconLabelMaxBytes, BeaconBurst]
when_omitted:
  kind: value
  value: "4"
---

`BeaconChangesPerSecond` is how many beacon changes a player earns back per second, up to [`BeaconBurst`](/keys/beaconburst/). A change is a placement, a label edit or a deletion. At the default `4` with a burst of `8`, eight changes can be made at once and one more becomes available every 250 milliseconds.

The value is clamped to `1` through `60` when read. [Mission beacons](/systems/beacons/) describes the rest of the limits.
