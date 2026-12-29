---
key: SkirmishBeacons
scope: client-settings
label: Skirmish beacons
summary: Turns mission beacons on in a single-player skirmish.
see_also: [Beacons, BeaconOwnerLimit, BeaconMatchLimit, BeaconLabelMaxBytes, BeaconChangesPerSecond, BeaconBurst]
when_omitted:
  kind: value
  value: "no"
---

`SkirmishBeacons=yes` allows mission beacons in a skirmish against the computer. It is separate from [`Beacons`](/keys/beacons/), which controls network games, so setting one does not turn the other on. The default `no` turns skirmish beacons off.

A skirmish beacon is placed on the tactical map with the [Place Beacon](/commands/placebeacon/) command, which has no default key. [Mission beacons](/systems/beacons/) describes the behavior and limits.

The game reads this value from the `[Options]` section of `sun.ini` at startup and writes it back when the options are saved. No dialog offers it.
