---
key: Side
scope: campaign
label: Campaign loading screen side
see_also: ["CD", "Scenario", "Description"]
when_omitted:
  kind: value
  value: "-1"
  note: The loading screen follows the campaign's CD value.
---

```ini title="BATTLE.INI"
[GDI1]
Scenario=Maps/Missions/GDI1A.MAP
CD=0
Side=1
```

`Side=` selects which side's artwork the campaign shows while every mission loads. `0` selects the first side's artwork and `1` the second side's. In the stock rules these are GDI and Nod. `-1`, and leaving the key out, lets [`CD`](/keys/cd/) and, when `CD` is above `1`, [`Scenario`](/keys/scenario/#scope-campaign) choose the artwork as before. Any other value has no artwork of its own and shows the first side's artwork.

The artwork is chosen independently of the campaign's disc, its introduction movie, and the scenario's `Player=` house. `Side=` changes only the loading screen: the mission's country, speech side and interface side still come from the mission, and the campaign's introduction movie still follows `CD=`.

Each side has two pictures for each screen size, and one of the two is picked at random on every load. The first side uses `LOAD400C.PCX` and `LOAD400D.PCX`, `LOAD480C.PCX` and `LOAD480D.PCX`, or `LOAD600C.PCX` and `LOAD600D.PCX`. The second side uses the matching `A` and `B` names. The engine uses the `480` pair for 640x480, the `600` pair for 800x600 and larger, and the `400` pair for other sizes.

If the chosen picture is missing, the game shows the first side's picture for the same screen size and uses its loading-bar position. This fallback applies when a custom campaign selects the second side's artwork but the installation does not provide it. If the first side's picture is missing too, no loading picture is drawn and the loading bars remain.

A launch file's [`CustomLoadScreen`](/formats/spawn-ini/#what-a-player-is-shown) replaces this artwork whatever `Side=` is, as long as the named picture is found.
