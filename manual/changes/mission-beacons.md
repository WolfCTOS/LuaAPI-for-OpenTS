---
title: Add optional mission-scoped beacons
category: feature
release: 0.3.0
targets:
- type: system
  id: beacons
  effect: added
- type: key
  id: Beacons
  effect: added
- type: key
  id: SkirmishBeacons
  effect: added
- type: key
  id: BeaconOwnerLimit
  effect: added
- type: key
  id: BeaconMatchLimit
  effect: added
- type: key
  id: BeaconLabelMaxBytes
  effect: added
- type: key
  id: BeaconChangesPerSecond
  effect: added
- type: key
  id: BeaconBurst
  effect: added
- type: command
  id: PlaceBeacon
  effect: added
- type: command
  id: EditBeacon
  effect: added
- type: command
  id: DeleteBeacon
  effect: added
credit:
- ZivDero
---

Players can now place, edit and delete their own labeled beacon markers on the tactical map and radar, with optional network support through `[Options]` settings in `sun.ini` and a separate skirmish opt-in. Owners and mutual allies see each other's beacons, full-map observers see all active owners' markers, and coaches see allied markers, while markers stay outside the simulation, checksums, saves and replays and are cleared when a mission ends, restarts or loads.
