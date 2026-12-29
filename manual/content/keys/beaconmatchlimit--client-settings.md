---
key: BeaconMatchLimit
scope: client-settings
label: Markers per match
summary: How many active beacons every owner together may have before a placement is refused.
see_also: [Beacons, SkirmishBeacons, BeaconOwnerLimit, BeaconLabelMaxBytes, BeaconChangesPerSecond, BeaconBurst]
when_omitted:
  kind: value
  value: "128"
---

`BeaconMatchLimit` is the total number of active markers allowed in a match across all owners. A placement that would add one more marker above this limit is refused, and the placing player sees `The beacon was not changed.`. Replacing one of the owner's own oldest markers at [`BeaconOwnerLimit`](/keys/beaconownerlimit/) does not raise the total, so it is still allowed.

The value is clamped to `1` through `512` when read. [Mission beacons](/systems/beacons/) describes the rest of the limits.
