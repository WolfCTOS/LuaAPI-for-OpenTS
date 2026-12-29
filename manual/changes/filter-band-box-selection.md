---
title: Filter flagged types from band selections
category: feature
release: 0.3.0
targets:
- type: key
  id: FilterFromBandBoxSelection
  effect: added
- type: key
  id: FilterBandBoxSelection
  effect: added
- type: system
  id: band-selection
  effect: changed
- type: command
  id: fixed:ignore-band-selection-filter
  effect: added
credit: [ZivDero, Rampastring]
---

A type with `FilterFromBandBoxSelection=yes` is left out of a band selection that also catches unflagged types. A box that catches only flagged types selects them. A Shift band adds flagged types only when the current selection already contains one. Holding Alt skips the filter for one band, and `FilterBandBoxSelection=no` under `[Options]` in `SUN.INI` disables it for all bands.
