---
command_id: PlaceBeacon
---

Arms placement of a beacon at the next left click on the tactical map. The click opens the label editor with `Beacon: `; press Enter to place the marker with the typed label, press Enter with an empty label to place an unlabeled marker, or press Escape to cancel without placing anything.

The command does nothing in a campaign, when beacons are off for the game type, or while the local house is an observer, defeated or a coach. Running the command again while it is armed cancels it, and Escape also cancels it.

[`KEYBOARD.INI`](/formats/keyboard-ini/) may bind this command, but no key is assigned to it by default. [Mission beacons](/systems/beacons/) describes the audiences and limits.
