---
key: BeaconBurst
scope: client-settings
label: Beacon burst
summary: How many beacon changes can be saved up and made at once.
see_also: [Beacons, SkirmishBeacons, BeaconOwnerLimit, BeaconMatchLimit, BeaconLabelMaxBytes, BeaconChangesPerSecond]
when_omitted:
  kind: value
  value: "8"
---

`BeaconBurst` is the size of the beacon change budget. It is the most changes a player can make at once, and the cap the budget refills to at [`BeaconChangesPerSecond`](/keys/beaconchangespersecond/). A change made while the budget is empty is refused and shows `The beacon was not changed.`.

The value is clamped to `1` through `256` when read. [Mission beacons](/systems/beacons/) describes the rest of the limits.
