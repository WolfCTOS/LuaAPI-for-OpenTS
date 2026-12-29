---
format_id: mouse-ini
title: MOUSE.INI
summary: Sets the frames, animation rates and hotspots of the game's mouse cursors, and adds named cursors.
kind: file
filenames:
  - MOUSE.INI
source_files:
  - code/mouse.cpp
  - code/mouse.h
related:
  - type: format
    id: shp
  - type: using
    id: porting-vinifera-mods
---

`MOUSE.INI` changes the cursor frames, animation and hotspot that normally come from the engine's built-in table, using the `[MouseTypes]` section. It is optional: a cursor with no entry keeps its stock settings, and without the file every cursor keeps them.

The game reads `MOUSE.INI` once at startup, after it loads `MOUSE.SHP`. A loose `MOUSE.INI` in a folder the game searches replaces one inside an archive; [OPENTS.INI](/formats/opents-ini/#the-order-files-are-searched-for-in) lists that order. Edits take effect at the next launch.

```ini title="MOUSE.INI"
[MouseTypes]
Enter=0,8,3,100,4,6,center,middle
CustomCursor=120,4,5,130,2,2,12,8
```

Each entry is one cursor. The eight values are separated by commas and must all be present:

`<StartFrame>,<FrameCount>,<FrameRate>,<SmallFrame>,<SmallFrameCount>,<SmallFrameRate>,<HotspotX>,<HotspotY>`

| Field | Meaning |
| --- | --- |
| `StartFrame` | First frame of the normal cursor in `MOUSE.SHP`, counted from 0. |
| `FrameCount` | Number of normal animation frames. Must be at least 1. |
| `FrameRate` | Ticks between normal animation frames. `0` stops the animation. |
| `SmallFrame` | First frame of the small cursor, or `-1` for no small cursor. |
| `SmallFrameCount` | Number of small animation frames. `0` means the cursor has no small cursor. |
| `SmallFrameRate` | Ticks between small animation frames. `0` stops the small animation. |
| `HotspotX` | `left`, `center`, `right`, or a whole number of pixels from the left edge. |
| `HotspotY` | `top`, `middle`, `bottom`, or a whole number of pixels from the top edge. |

## Frame ranges

The normal cursor and the small cursor each have their own frame count and frame rate, so a small cursor can animate at a different speed or length from its normal version. The small cursor is used only when the game asks for the small cursor and the entry has one.

`SmallFrame=-1` or `SmallFrameCount=0` gives the cursor no small cursor. Asking for the small cursor then shows the normal cursor instead, and the normal cursor's frames and rate keep applying.

An entry with fewer or more than eight values, or a value that is not a whole number or a listed hotspot name, is ignored in the same way as an invalid normal frame range.

The game checks both frame ranges against the number of frames in `MOUSE.SHP`:

- If the normal range starts before frame 0, has fewer than one frame, or starts at or past the end of `MOUSE.SHP`, the entry is ignored. A stock cursor keeps its stock settings, and a new cursor name is not added.
- If a frame range starts inside the image but runs past its last frame, the frame count is shortened so the last frame drawn is the last frame of `MOUSE.SHP`.
- If the small range starts at or past the end of `MOUSE.SHP`, the cursor gets no small cursor. A small range that runs past the end is shortened the same way.
- A negative frame rate is read as `0`.

A missing `MOUSE.SHP` keeps the existing guard: no cursor is drawn, whatever frame range the table holds.

## Hotspots

`HotspotX` values are `left` for the left edge, `center` for half the cursor width, and `right` for the right edge. `HotspotY` values are `top`, `middle` for half the cursor height, and `bottom`. A whole number sets that offset in pixels from the upper-left corner instead. The cursor builder clamps the final hotspot to the cursor image, so a negative number or a value at or past the edge still points at a pixel inside it.

## Stock cursor names

Every stock cursor can be overridden by its name. Entries are matched without regard to letter case. A name not in this table adds a new named cursor to the table for engine code that selects a cursor by name; no current setting selects one, so a new name stays unused until another setting names it.

The values below are the defaults in field order.

| Name | Default |
| --- | --- |
| `Normal` | `0,1,0,1,1,0,left,top` |
| `ScrollN` | `2,1,0,-1,0,0,center,top` |
| `ScrollNE` | `3,1,0,-1,0,0,right,top` |
| `ScrollE` | `4,1,0,-1,0,0,right,middle` |
| `ScrollSE` | `5,1,0,-1,0,0,right,bottom` |
| `ScrollS` | `6,1,0,-1,0,0,center,bottom` |
| `ScrollSW` | `7,1,0,-1,0,0,left,bottom` |
| `ScrollW` | `8,1,0,-1,0,0,left,middle` |
| `ScrollNW` | `9,1,0,-1,0,0,left,top` |
| `NoScrollN` | `10,1,0,-1,0,0,center,top` |
| `NoScrollNE` | `11,1,0,-1,0,0,right,top` |
| `NoScrollE` | `12,1,0,-1,0,0,right,middle` |
| `NoScrollSE` | `13,1,0,-1,0,0,right,bottom` |
| `NoScrollS` | `14,1,0,-1,0,0,center,bottom` |
| `NoScrollSW` | `15,1,0,-1,0,0,left,bottom` |
| `NoScrollW` | `16,1,0,-1,0,0,left,middle` |
| `NoScrollNW` | `17,1,0,-1,0,0,left,top` |
| `CanSelect` | `18,13,4,-1,0,0,center,middle` |
| `CanMove` | `31,10,4,42,10,4,center,middle` |
| `NoMove` | `41,1,0,52,1,0,center,middle` |
| `StayAttack` | `53,5,4,63,5,4,center,middle` |
| `CanAttack` | `58,5,4,63,5,4,center,middle` |
| `AreaGuard` | `68,5,4,73,5,4,center,middle` |
| `Tote` | `78,10,4,-1,0,0,center,middle` |
| `NoTote` | `88,1,0,-1,0,0,center,middle` |
| `Enter` | `89,10,4,100,10,4,center,middle` |
| `NoEnter` | `99,1,0,63,1,0,center,middle` |
| `Deploy` | `110,9,4,-1,0,0,center,middle` |
| `NoDeploy` | `119,1,0,-1,0,0,center,middle` |
| `Undeploy` | `120,9,4,-1,0,0,center,middle` |
| `Sell` | `129,10,4,-1,0,0,center,middle` |
| `SellUnit` | `139,10,4,-1,0,0,center,middle` |
| `NoSell` | `149,1,0,-1,0,0,center,middle` |
| `GRepair` | `150,20,4,-1,0,0,center,middle` |
| `Repair` | `170,20,4,-1,0,0,center,middle` |
| `NoRepair` | `190,1,0,-1,0,0,center,middle` |
| `Waypoint` | `191,10,4,-1,0,0,center,middle` |
| `PlaceWaypoint` | `201,10,4,-1,0,0,center,middle` |
| `NoPlaceWaypoint` | `211,1,0,-1,0,0,center,middle` |
| `SelectWaypoint` | `212,7,4,-1,0,0,center,middle` |
| `EnterWaypointMode` | `219,10,4,-1,0,0,center,middle` |
| `FollowWaypoint` | `229,10,4,-1,0,0,center,middle` |
| `ToteWaypoint` | `239,10,4,-1,0,0,center,middle` |
| `RepairWaypoint` | `249,10,4,-1,0,0,center,middle` |
| `AttackWaypoint` | `259,10,4,-1,0,0,center,middle` |
| `EnterWaypoint` | `269,10,4,-1,0,0,center,middle` |
| `LoopWaypointPath` | `356,1,0,-1,0,0,center,middle` |
| `AirStrike` | `279,20,4,-1,0,0,center,middle` |
| `ChemBomb` | `299,10,4,-1,0,0,center,middle` |
| `Demolitions` | `309,10,4,-1,0,0,center,middle` |
| `NuclearBomb` | `319,10,4,-1,0,0,center,middle` |
| `TogglePower` | `329,16,2,-1,0,0,center,middle` |
| `NoTogglePower` | `345,1,0,-1,0,0,center,middle` |
| `Heal` | `346,10,4,42,10,4,center,middle` |
| `EMPulse` | `357,20,3,-1,0,0,center,middle` |
| `EMPulseRange` | `377,1,0,-1,0,0,center,middle` |
| `ScrollCoast` | `378,1,0,-1,0,0,center,middle` |
| `ScrollCoastN` | `379,1,0,-1,0,0,center,middle` |
| `ScrollCoastNE` | `380,1,0,-1,0,0,center,middle` |
| `ScrollCoastE` | `381,1,0,-1,0,0,center,middle` |
| `ScrollCoastSE` | `382,1,0,-1,0,0,center,middle` |
| `ScrollCoastS` | `383,1,0,-1,0,0,center,middle` |
| `ScrollCoastSW` | `384,1,0,-1,0,0,center,middle` |
| `ScrollCoastW` | `385,1,0,-1,0,0,center,middle` |
| `ScrollCoastNW` | `386,1,0,-1,0,0,center,middle` |
| `PatrolWaypoint` | `387,10,4,-1,0,0,center,middle` |

## System cursor option

[`SystemCursor`](/keys/systemcursor/) replaces the menu and dialog arrow with the Windows pointer. The battlefield cursors described here stay the game's own cursors at either setting, so a configured cursor is still drawn with `SystemCursor=yes`.

## Compatibility with Vinifera

The `[MouseTypes]` section, the stock cursor names, the eight field order and the named hotspot values follow Vinifera's `MOUSE.INI`. A Vinifera file works without edits, including its `SmallFrame=-1` entries and its numeric hotspots. OpenTS also accepts `SmallFrameCount=0` to turn off the small variant and logs invalid entries to the debug log.
