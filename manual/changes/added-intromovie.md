---
title: Set a campaign's intro movie
category: feature
release: 0.3.0
targets:
- type: key
  id: IntroMovie
  effect: added
credit:
- ZivDero
- CCHyper
- tomsons26
---

A campaign can now set `IntroMovie=` in its section of `BATTLE.INI` to name the movie that plays before its first mission briefing, whatever its `CD=` value is. The value must be a movie name registered in `[Movies]`; a campaign that omits the key keeps the `CD=`-based `INTR<n>.VQA` and `INTRO.VQA` fallback.
