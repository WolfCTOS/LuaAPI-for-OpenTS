---
title: Mission beacons
summary: Optional markers owners can place on the map for their allies, observers and coaches, kept outside the simulation, saves and replays.
category: multiplayer-networking
keys:
  - Beacons
  - SkirmishBeacons
  - BeaconOwnerLimit
  - BeaconMatchLimit
  - BeaconLabelMaxBytes
  - BeaconChangesPerSecond
  - BeaconBurst
related:
  - type: command
    id: PlaceBeacon
  - type: command
    id: EditBeacon
  - type: command
    id: DeleteBeacon
  - type: system
    id: observers
  - type: system
    id: chat
  - type: system
    id: network-packet-validation
  - type: format
    id: keyboard-ini
---

A beacon is a marker with an optional label placed on a map cell. An owner places, edits and deletes only their own markers. Beacons are client-side information: they are never part of the simulation, the state checksum, a saved game or a replay.

## Switching beacons on

Beacons are off unless configured in the `[Options]` section of `sun.ini`:

| Setting | Controls | Default |
| --- | --- | --- |
| [`Beacons`](/keys/beacons/) | Network games, both LAN and online | `no` |
| [`SkirmishBeacons`](/keys/skirmishbeacons/) | Single-player skirmish | `no` |

Campaign missions never allow beacons, whichever setting is set. A network peer whose game has beacons off ignores beacon traffic and is still allowed in the match. Every machine in a network game should use the same beacon settings so their markers and limits agree; beacons do not affect simulation checksums even when they differ.

When beacons are on, the [Place Beacon](/commands/placebeacon/), [Edit Beacon](/commands/editbeacon/) and [Delete Beacon](/commands/deletebeacon/) commands are available. None has a default key; bind them in [`KEYBOARD.INI`](/formats/keyboard-ini/).

## Placing, editing and deleting

1. Run Place Beacon, then left-click a playable cell of the tactical map.
2. The label editor opens with `Beacon: `. Type up to [`BeaconLabelMaxBytes`](/keys/beaconlabelmaxbytes/) UTF-8 bytes, then press Enter. Enter with an empty label places an unlabeled marker; Escape cancels the placement.
3. Run Edit Beacon and click one of your own markers to change its label.
4. Run Delete Beacon and click one of your own markers to remove it.

A click while a beacon command is armed is used by that command and is not passed to normal selection. Escape cancels an armed command. Only a live player may change markers; an observer, a coach and a defeated player can only look.

Markers appear on the tactical map and on the radar pane, in the owner's color. A marker or label is drawn only when the viewer may see it and the cell has already been mapped for that viewer, so a marker on unexplored ground never reveals terrain or objects.

## Who receives a beacon

| Viewer | Markers shown | Can change |
| --- | --- | --- |
| Owner | Own markers | Yes |
| Another player | Markers of owners that are mutually allied with the viewer | No |
| Full-map observer or defeated player without coach mode | All active owners' markers | No |
| Coach (defeated player with coach mode) | Markers of mutually allied active owners | No |

The sender checks this audience before sending any label, and the receiver checks it again before storing and before drawing. A request for a state transfer is checked the same way, and a marker is removed from a viewer's copy as soon as the owner leaves, is defeated, or is no longer in the viewer's audience. A player with beacons off receives nothing.

## Limits

All limits are finite and configurable; out-of-range values are clamped when read.

| Limit | Default | Range | Behavior |
| --- | --- | --- | --- |
| [`BeaconOwnerLimit`](/keys/beaconownerlimit/) | `16` | `1` to `64` | At the limit, the owner's oldest marker is replaced |
| [`BeaconMatchLimit`](/keys/beaconmatchlimit/) | `128` | `1` to `512` | A placement above the limit is refused; another owner's marker is never removed |
| [`BeaconLabelMaxBytes`](/keys/beaconlabelmaxbytes/) | `127` | `1` to `127` | Labels are counted in UTF-8 bytes |
| [`BeaconChangesPerSecond`](/keys/beaconchangespersecond/) | `4` | `1` to `60` | Rate at which the change budget refills |
| [`BeaconBurst`](/keys/beaconburst/) | `8` | `1` to `256` | Most changes that can be made at once |

Placement, label edits and deletions each spend one change from the budget. A refused change shows `The beacon was not changed.` and leaves the marker set unchanged. The insertion limit check keeps the owner's oldest marker replacement separate from the match-wide limit: replacing your own oldest marker does not increase the total, while adding a marker for a player below their own limit is refused when the match is already full.

The defaults fit a full eight-house match: `8` owners times `16` markers equals the `128` match limit. One beacon operation fits inside the existing fixed global packet, so the global packet's wire size does not change.

## Network operation

Beacons use their own out-of-band global packet command, `NET_BEACON`, carried in the existing global session channel. They are never sent as chat lines or as simulation events. The packet is a fixed 33-byte header followed by the label:

| Field | Size | Meaning |
| --- | --- | --- |
| Version | 1 byte | Protocol version, currently `1` |
| Kind | 1 byte | `PLACE`, `UPDATE`, `DELETE`, `SNAPSHOT`, `STATUS` or `REQUEST` |
| Owner | 1 byte | House that owns the marker; must match the packet source |
| Target | 1 byte | Owner a `REQUEST` asks for a snapshot |
| Mission | 4 bytes | Sender's mission generation token |
| OpSeq | 4 bytes | Per-owner operation sequence; also the revision for `STATUS` |
| MarkerID | 4 bytes | Identity of the marker; a placement uses its own OpSeq |
| Cell X, Cell Y | 4 bytes each | Map cell |
| SnapshotRevision | 4 bytes | Revision a `SNAPSHOT` chunk belongs to |
| ChunkIndex, ChunkCount | 1 byte each | Position and total of snapshot chunks |
| SnapshotCount | 2 bytes | Number of active markers in the snapshot |
| LabelLength | 1 byte | Label bytes that follow |
| Label | 0 to 127 bytes | Validated UTF-8 without embedded NUL |

The sender's house is established from the session address, and a packet that names a different owner is refused. Labels over the configured length, invalid UTF-8, embedded NULs, invalid cells and invalid operation fields are refused.

Each owner's changes carry a strictly increasing `OpSeq` within a mission. A marker records the newest sequence applied to it, so duplicates and late operations do not change it, and a deletion leaves a tombstone that a later-arriving placement cannot undo. An owner's active set is also periodically announced by `STATUS` and transferred by `SNAPSHOT` chunks when a receiver detects a gap, a missing tail or a mission change. A snapshot is merged only after every chunk arrives and never replaces a newer live change, so loss, duplication, reordering and deletion-before-placement all converge to the owner's marker set for every permitted viewer. A mission generation token on every operation makes operations from an earlier mission stale.

## Lifetime

Beacons last for the current mission only. They are cleared when a mission starts or restarts, when a saved game is loaded, and when the match ends. They are also removed for owners who leave or are defeated. They are not written to saves and are not recorded in replays.
