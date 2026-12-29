---
title: Add an Only Harvesters quarry for team attack missions
category: feature
release: 0.3.0
targets:
- type: enum
  id: QuarryType
  effect: changed
- type: system
  id: target-selection
  effect: changed
credit: [ZivDero]
---

Team attack missions accept quarry `10`, named Only Harvesters, which selects only vehicles whose type sets `Harvester=yes`. Refineries, other structures, infantry, aircraft and other vehicles are skipped. The existing Harvesters quarry keeps its targets. The value follows Vinifera's quarry 10.
