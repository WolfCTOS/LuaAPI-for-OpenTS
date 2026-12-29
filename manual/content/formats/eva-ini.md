---
format_id: eva-ini
title: EVA.INI
summary: Defines the named speech announcements used by EVA and Play speech actions, replacing every built-in announcement when present.
kind: file
filenames:
  - EVA.INI
  - EVA01.INI
related:
  - { type: format, id: aud }
  - { type: format, id: opents-ini }
  - { type: system, id: eva-speech }
source_files:
  - code/init.cpp
  - code/voxini.cpp
  - code/vox.cpp
---

The game reads `EVA.INI` and `EVA01.INI` at startup. Each file that exists is read, with `EVA01.INI` read over `EVA.INI`, whether or not Firestorm is installed. The `Eva` and `EvaExpansion` keys in [OPENTS.INI](/formats/opents-ini/) can name other files. When neither file is present, the built-in announcements are used.

A custom announcement list replaces every built-in announcement. No built-in announcement is added to it, and there are no reserved entry numbers. If a custom list omits a name that the engine requests, that request plays nothing.

```ini title="EVA.INI"
[DialogList]
0=EVA_MissionAccomplished
1=EVA_UnitReady

[EVA_MissionAccomplished]
Sound=00-I026

[EVA_UnitReady]
Sound=00-I076
GDI=GDI-I076
```

In this example, `EVA_MissionAccomplished` plays `00-I026`, and `EVA_UnitReady` plays `GDI-I076` when the mission's speech side is GDI and `00-I076` for every other side.

## `[DialogList]`

The `[DialogList]` section is required. Each value registers one announcement name. The key to the left of `=` only labels the line; the order of the lines does not matter, and references are looked up by name.

- A name can be up to 64 characters long and cannot contain whitespace or a comma. It cannot be `none`, `<none>` or a number.
- Names are unique ignoring case, so `MY_LINE` and `my_line` are duplicates.
- Every name must have a section of its own with at least one assignment in the same combined file. Section names are case-sensitive, so write the section exactly as the name in `[DialogList]`.

The whole custom list is refused if any of these holds:

- `[DialogList]` is missing or empty;
- a name is empty, too long, contains whitespace or a comma, is `none` or `<none>`, or is a number;
- two entries have the same name ignoring case;
- an entry's section is missing;
- an entry's `Sound=` or side-specific value is longer than 64 characters, or contains whitespace, a comma, a dot, `/`, `\` or `:`.

When a custom list is refused, the game writes a diagnostic to the debug log and keeps the built-in announcements.

## Entry sections

Each registered name reads its section:

| Key | Meaning |
| --- | --- |
| `Sound=` | Base file name of the audio file, without a dot or extension. Defaults to the announcement name when omitted or empty. |
| *Side name* | Base file name, without a dot or extension, used instead of `Sound=` when the mission's [SpeechSide](/keys/speechside/) or the player's side has this name. Any key that is not one of the reserved speech keys is read as a side override. |

The file is looked up with the same extensions and search order as a sound effect: `.WAV`, `.OGG`, `.FLAC`, `.MP3`, then `.AUD`. A side override that names no file that can be opened falls back to the entry's `Sound=`; when neither file can be opened, the line is skipped and the next waiting line plays. A missing file is not a malformed registry, and it does not refuse the list.

The side name is the Side's section name in the rules `[Sides]` list. A side with no override uses `Sound=`. A side override does not change which announcement is requested, so reordering or renaming other entries never changes its target.

Keys reserved for speech settings that OpenTS does not read, such as `Text=`, `Category=`, `Priority=`, `Control=`, `Delay=`, `Volume=` and `FShift=`, are ignored. In particular, `Category=` does not affect whether [Disable Speech](/mapping/actions/taction-disable-speech/) suppresses the announcement. [EVA speech](/systems/eva-speech/#turning-eva-off) gives the rule that decides which announcements are EVA lines.

## References in maps, rules and saves

- [Play speech](/mapping/actions/taction-play-speech/) trigger actions and [Play speech](/mapping/missions/tmission-play-speech/) team missions store the announcement name, not a position in the list.
- A map or team entry that stores an old speech number is translated at load time to the historical built-in name of that number. If the active list omits that name, the request stays silent.
- Rules keys such as [`VoxUnitPromoted`](/keys/voxunitpromoted/) and the superweapon voice keys accept a stable announcement name, a historical speech file name such as `00-I076`, or a legacy speech number. They store the resolved announcement name.
- A save game carries the active announcement names and their sound mappings and restores them before any saved rule, type or object uses them. Pending speech is never saved. [EVA speech](/systems/eva-speech/) describes what happens when a requested name is missing.
