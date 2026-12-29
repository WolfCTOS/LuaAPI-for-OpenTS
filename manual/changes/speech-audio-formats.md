---
title: Play speech lines from WAV, OGG, FLAC and MP3 files
category: fix
release: 0.3.0
targets:
- type: system
  id: eva-speech
  effect: changed
- type: format
  id: aud
  effect: changed
credit: [ZivDero]
---

A speech line now plays from a `.WAV`, `.OGG`, `.FLAC` or `.MP3` file as well as an `.AUD` file, found by the same search and in the same order as sound effect samples. Before, only an `.AUD` file played.
