---
title: Play both side intros from the main menu
category: feature
release: 0.3.0
targets:
- type: system
  id: campaign-progression
  effect: changed
credit:
- ZivDero
- CCHyper
- tomsons26
---

The main menu's Intro / Sneak Peek item now plays `INTR0.VQA` and `INTR1.VQA`, in that order, for each file that exists, before `SIZZLE1.VQA`. It used to play only `INTR0.VQA`, or `INTRO.VQA`, so a deployment holding both renamed intros never showed the Nod one there. `INTRO.VQA` plays instead when neither renamed file exists, and a missing movie is skipped without stopping the sequence.
