---
key: Beacons
scope: client-settings
label: Network beacons
summary: Turns mission beacons on in network games.
see_also: [SkirmishBeacons, BeaconOwnerLimit, BeaconMatchLimit, BeaconLabelMaxBytes, BeaconChangesPerSecond, BeaconBurst]
when_omitted:
  kind: value
  value: "no"
---

`Beacons=yes` allows mission beacons in a network game, which covers LAN games and games started through a matchmaking client. The default `no` turns them off: the beacon commands do nothing, no markers are sent, and received markers are ignored. [Mission beacons](/systems/beacons/) describes placement, audiences and clearing.

Beacons in a skirmish need [`SkirmishBeacons=yes`](/keys/skirmishbeacons/); campaign missions never use beacons. A player whose game has beacons off takes no part in beacons but is not dropped from the match.

The game reads this value from the `[Options]` section of `sun.ini` at startup and writes it back when the options are saved. No dialog offers it.
