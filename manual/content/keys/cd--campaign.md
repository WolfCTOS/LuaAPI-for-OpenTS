---
key: CD
scope: campaign
label: Campaign disc
see_also: ["Scenario", "FinalMovie", "IntroMovie", "RequiredAddon"]
when_omitted:
  kind: value
  value: "-1"
---

`0` names the GDI disc, `1` the Nod disc and `2` the Firestorm disc, and `-1` names none. The game never asks for a disc. The number decides which side's artwork the loading screen shows, and which introduction movie plays when the campaign does not set [`IntroMovie`](/keys/intromovie/).

When [`IntroMovie`](/keys/intromovie/) is not set and this value is below `2`, `-1` included, the campaign opens with `INTR<n>.VQA` before its first mission's briefing, where `n` is this value, and `INTRO.VQA` plays when that file is missing. A campaign that sets `IntroMovie` plays that movie whatever this value is. [Campaign progression](/systems/campaign-progression/#the-campaign-level-number) gives the other conditions the movie waits for.

A campaign mission's loading screen shows GDI artwork for `0` and Nod artwork for `1`. Each side has two pictures for each screen size, and one of the two is picked at random on every load. A negative value, `-1` included, gets the GDI artwork.

For a value above `1`, the campaign's [`Scenario`](/keys/scenario/#scope-campaign) value decides instead. If it contains `GDI` anywhere, folder names included and in any letter case, the loading screen shows GDI artwork for every mission of the campaign; otherwise it shows Nod artwork.

A launch file's [`CustomLoadScreen`](/formats/spawn-ini/#what-a-player-is-shown) replaces this artwork whatever this value is, as long as the named picture is found.
