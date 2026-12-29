---
format_id: ui-ini
title: UI.INI
summary: Sets how a selected object's order lines, a firing vehicle's sighting laser, control group numbers and health bars are drawn, and which loading picture each house shows.
kind: file
source_files:
  - code/uicontrol.cpp
  - code/init.cpp
  - code/scenario.cpp
filenames:
  - UI.INI
key_scopes:
  - file: ui.ini
    section:
      kind: literal
      name: Ingame
  - file: ui.ini
    section:
      kind: literal
      name: Pips
related:
  - type: system
    id: action-lines
  - type: format
    id: opents-ini
  - type: using
    id: configuration-files
---

The file is optional and every key has a default, so a file names only what it changes. The order-line, sighting-laser and health-bar keys go in `[Ingame]`, the control group number keys go in `[Pips]`, and the loading-screen layouts go in `[LoadingScreens]`. The values below are examples.

```ini title="UI.INI"
[Ingame]
AlwaysShowActionLines=yes
MovementLineDashed=yes
MovementLineColor=0,255,0
NavComQueueLineThick=yes
InfantryHealthBarPos=-5,-20

[Pips]
UnitWithPipGroupNumberOffset=-4,-15
```

Write a color as three numbers from 0 to 255 for red, green and blue, separated by commas. A color value that does not start with three comma-separated numbers keeps the default. Anything after the third number is ignored. [Action lines](/systems/action-lines/) explains what each line is and when it is drawn.

## Loading screens

`[LoadingScreens]` chooses the picture and progress-text position while a scenario loads. Each entry has this form:

```text
<house index>,<picture name>,<layout width>,<layout height>[,<singleplayer x>,<singleplayer y>,<multiplayer x>,<multiplayer y>]
```

| Field | Meaning |
| --- | --- |
| House index | The house's position in the `[Houses]` list, counted from `0`: `0` is the first house (GDI in the standard rules), `1` the second (Nod), and so on for every house the rules declare, including mod houses. |
| Picture name | The PCX file name without `.PCX`, which the game appends. Use a unique key to the left of `=` for each entry; the keys themselves are only names, and entries are read in file order. |
| Layout width, height | Positive whole numbers. Both must be no greater than the screen's width and height for the entry to qualify. |
| Singleplayer x, y | Optional position of the progress bars and text in a campaign or skirmish game. Both numbers must be above `0`. |
| Multiplayer x, y | Optional position in a network game. Both numbers must be above `0`. |

The game considers only entries for the house being played whose layout fits the screen. It uses the entry with the largest layout area; when several entries have that area, it picks one at random with the game's local, non-synchronized random generator. The picture is centered on the screen, and the position is measured from the top-left corner of the layout, so the same entry works at resolutions larger than its layout.

When a position pair is omitted, not whole numbers, or has either number at or below `0`, that mode uses the built-in position for the layout:

| Layout size | Singleplayer | Multiplayer |
| --- | --- | --- |
| `640x400` | `436,161` | `566,158` |
| `640x480` | `436,192` | `566,183` |
| `800x600` | `546,239` | `711,233` |

Any other layout size uses the `640x400` positions. Write all four position numbers for a non-standard layout.

An entry with fewer than four fields, a house index below `0`, an empty picture name, or a layout width or height that is not a positive whole number is ignored, and the debug log records it. Fields after the eighth are ignored. A configured entry whose PCX file cannot be found is also skipped.

In a campaign game, the scenario file can have its own `[LoadingScreens]` section in the same form. A map entry that matches the house and fits the screen replaces the `UI.INI` choice; when several match, the same largest-area and random tie-break rules apply. Non-campaign games ignore the map's `[LoadingScreens]` section. A launch file's [`CustomLoadScreen`](/formats/spawn-ini/#what-a-player-is-shown) still wins when its file is found.

If no entry for the house qualifies, or none of the qualifying pictures is found, the game uses its built-in loading artwork for the player's side and screen size. The first two sides have their own artwork; other houses use the first side's. The loading-screen choice is presentation only and is not stored in saves or synchronized state.

```ini title="UI.INI"
[LoadingScreens]
0=0,LOAD400C,640,400
1=0,LOAD400D,640,400
2=0,LOAD600C,800,600,546,239,711,233
3=1,LOAD400A,640,400
4=1,LOAD400B,640,400
5=2,MYHOUSE600,800,600,546,239,711,233
```

## Control group numbers

An object whose pips are drawn also shows its control group number when it is in one of the player's ten control groups. The number is the group's key, `1` to `9`, or `0` for the tenth group. Eight `[Pips]` keys set where it is printed, one pair for each kind of object:

| Object | Without pips | With pips |
| --- | --- | --- |
| Vehicle | [`UnitGroupNumberOffset`](/keys/unitgroupnumberoffset/) | [`UnitWithPipGroupNumberOffset`](/keys/unitwithpipgroupnumberoffset/) |
| Infantry | [`InfantryGroupNumberOffset`](/keys/infantrygroupnumberoffset/) | [`InfantryWithPipGroupNumberOffset`](/keys/infantrywithpipgroupnumberoffset/) |
| Structure | [`BuildingGroupNumberOffset`](/keys/buildinggroupnumberoffset/) | [`BuildingWithPipGroupNumberOffset`](/keys/buildingwithpipgroupnumberoffset/) |
| Aircraft | [`AircraftGroupNumberOffset`](/keys/aircraftgroupnumberoffset/) | [`AircraftWithPipGroupNumberOffset`](/keys/aircraftwithpipgroupnumberoffset/) |

An object uses the "with pips" key when its type's pip row, which [`MaxPips`](/keys/maxpips/) describes, has a length other than zero. A type with [`PipScale=Ammo`](/keys/pipscale/) and the default unlimited [`Ammo`](/keys/ammo/) counts as having pips even though it draws none.

Each value is two whole numbers, a horizontal and a vertical offset in pixels, separated by a comma. Positive values move the number right and down. The offset is measured from the point the object's pips are laid out from, and the number's top-left corner is placed there:

- for a structure, or a vehicle with [`IsCoreDefender=yes`](/keys/iscoredefender/#scope-unittype), that point is the left-hand corner of its footprint at ground level;
- for any other object, it is 10 pixels left of and 10 pixels below the object's position.

The defaults are `-4,-4` without pips and `-4,-8` with pips. A value that does not start with two comma-separated numbers keeps the default, and anything after the second number is ignored.

Vinifera reads the same eight keys from `[Ingame]`, so move them to `[Pips]` when reusing a Vinifera file. Setting all eight to `-8,-33` gives the position Twisted Insurrection uses.

## Health bar positions

Infantry, vehicles and aircraft show their health as a row of pips. Two `[Ingame]` keys set where that row begins:

| Object | Key |
| --- | --- |
| Infantry | [`InfantryHealthBarPos`](/keys/infantryhealthbarpos/) |
| Vehicle or aircraft | [`UnitHealthBarPos`](/keys/unithealthbarpos/) |

A structure, and a vehicle with [`IsCoreDefender=yes`](/keys/iscoredefender/#scope-unittype), draw their health as a pip bar along the near edge of their footprint instead and use neither key.

Each value is two whole numbers, a horizontal and a vertical offset in pixels, separated by a comma. Positive values move the row right and down, while negative values move it left and up. The offset is measured from the object's position on screen. The first pip is centered on that offset point, and each later pip is two pixels further right, so the offset moves the whole row. A value that does not start with two comma-separated numbers keeps the default, and anything after the second number is ignored.

Vinifera reads the same two keys with the vertical offset first, so swap the two numbers when reusing a Vinifera file: `InfantryHealthBarPos=-24,-5` becomes `InfantryHealthBarPos=-5,-24`. Vinifera also moves the vehicle row one pixel left by default; set `UnitHealthBarPos=-16,-25` to match it.

## When the file is read

The game reads the file at startup, after it registers the game archives. It reads the file again each time a scenario or saved game loads, after mounting the archives of the player's side, so a copy inside a side's archive applies to games played as that side. It reads the file once more when a match ends and the menus return, after the side's archives [move behind the other archives](/formats/mix/#theater-side-and-speech-archives). Each read starts from the defaults, so only the keys in the copy read last take effect.

The file is opened through the game's file search, so it may be a loose file in any folder the game searches or be inside an archive. A loose copy is used ahead of an archived one. [OPENTS.INI](/formats/opents-ini/#the-order-files-are-searched-for-in) lists the folders and the order they are searched in, and its [`[Files]` section](/formats/opents-ini/#the-files-it-reads) can change the file name.
