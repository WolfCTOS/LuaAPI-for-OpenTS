---
title: Use named announcements and a replaceable EVA.INI registry
category: feature
release: 0.3.0
targets:
- type: format
  id: eva-ini
  effect: added
- type: system
  id: eva-speech
  effect: changed
- type: action
  id: TACTION_PLAY_SPEECH
  effect: changed
- type: mission
  id: TMISSION_PLAY_SPEECH
  effect: changed
credit: [ZivDero]
---

Announcements are now requested by stable names instead of fixed numbers. Without a custom list the built-in names are used. An `EVA.INI` (or `EVA01.INI`) `[DialogList]` replaces every built-in announcement, with no reserved numbers, and each entry's section names its `Sound=` file and optional per-side sound overrides. Malformed lists, duplicate names and missing entry sections are refused, while a missing audio file is handled as a missing speech file.

Old numeric speech values in map trigger actions and team data are translated to their historical built-in names when loaded. A missing announcement name plays nothing and writes a limited diagnostic instead of playing another entry. Play Speech actions and team missions store names, rules voice keys accept names as well as historical file names, and saves carry the active announcement names and mappings. Pending speech is never saved.
