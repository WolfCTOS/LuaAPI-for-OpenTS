---
title: Show the demolitions cursor for an engineer's damage entry
category: fix
release: 0.3.0
targets:
- type: system
  id: capture
  effect: changed
- type: key
  id: EngineerCaptureLevel
  effect: changed
credit: [ZivDero]
---

An engineer pointed at a visible non-allied structure that is too strong to capture now shows the demolitions cursor instead of the ordinary pointer. The enter cursor still marks a structure at or below `EngineerCaptureLevel`. A click on either cursor gives the same capture order, and over shroud the ordinary pointer stays.
