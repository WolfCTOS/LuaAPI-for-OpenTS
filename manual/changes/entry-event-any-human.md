---
title: Accept any human player in entry, crossing and zone events
category: feature
release: 0.3.0
targets:
- type: event
  id: TEVENT_PLAYER_ENTERED
  effect: changed
- type: event
  id: TEVENT_CROSS_HORIZONTAL
  effect: changed
- type: event
  id: TEVENT_CROSS_VERTICAL
  effect: changed
- type: event
  id: TEVENT_ENTERS_ZONE
  effect: changed
credit:
- ZivDero
---

The house value `-4` in Entered by..., Crosses Horizontal Line..., Crosses Vertical Line... and Zone Entry by... now accepts an object owned by any human player instead of naming one house. `-1` still accepts any house, and any other negative value never satisfies the event. Vinifera is credited for the `-4` value this follows.
