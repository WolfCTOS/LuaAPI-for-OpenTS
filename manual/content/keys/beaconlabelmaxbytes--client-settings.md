---
key: BeaconLabelMaxBytes
scope: client-settings
label: Beacon label length
summary: The largest beacon label, counted in UTF-8 bytes.
see_also: [Beacons, SkirmishBeacons, BeaconOwnerLimit, BeaconMatchLimit, BeaconChangesPerSecond, BeaconBurst]
when_omitted:
  kind: value
  value: "127"
---

`BeaconLabelMaxBytes` limits the encoded length of a beacon's optional label, counted in UTF-8 bytes rather than characters. The default `127` is the protocol maximum. The label editor cuts text longer than this at a character boundary, and an operation carrying a longer or malformed label is refused.

The value is clamped to `1` through `127` when read. [Mission beacons](/systems/beacons/) describes the rest of the limits.
