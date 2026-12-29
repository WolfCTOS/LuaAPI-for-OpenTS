---
command_id: HotkeyHelp
---

Opens a read-only panel beside the game listing every registered command with its current key, category and availability, or closes it when it is already open. The command has no default key; bind it in the keyboard options or under `[Hotkey]` in [`KEYBOARD.INI`](/formats/keyboard-ini/).

The key names are the ones the keyboard settings screen shows. A command without a key is marked `Unbound`. If two commands share one key, both rows are marked `Key conflict`. A command the current game type or session state does not allow stays listed with the reason, and no row runs a command. The panel follows the current bindings and availability while it is open, and opening it sends no orders and changes no binding.
