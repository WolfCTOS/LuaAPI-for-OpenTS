---
title: Show current hotkeys in a read-only help panel
category: feature
release: 0.3.0
targets:
- type: command
  id: HotkeyHelp
  effect: added
credit: [NiTeMind]
---

`HotkeyHelp` opens a read-only panel beside the game that lists every registered command with its current key, category and availability, or closes it when it is already open. It has no default key; bind it in the keyboard options or `KEYBOARD.INI`. Unavailable commands show why they cannot run, and no row runs a command or changes a binding.
