---
key: IntroMovie
scope: campaign
label: Campaign intro movie
summary: The movie that plays before a campaign's first mission briefing.
see_also: ["CD", "Scenario", "FinalMovie"]
when_omitted:
  kind: value
  value: none
  note: A campaign whose CD= is below 2 plays INTR<n>.VQA instead, or INTRO.VQA when that file is missing.
---

The movie plays before the first mission's briefing when the campaign starts fresh, whatever the campaign's [`CD=`](/keys/cd/) value is. Replaying a mission after a loss or restarting it from the menu skips the briefing, so the movie does not play then. [Campaign progression](/systems/campaign-progression/#the-campaign-level-number) covers the conditions and the fallback used when this key is omitted.

```ini title="BATTLE.INI"
[Battles]
1=MYCAMPAIGN

[MYCAMPAIGN]
Description=Custom campaign
Scenario=Maps/Missions/MYCAM01.MAP
CD=2
IntroMovie=MYINTRO
```

The value must be a movie name registered in the `[Movies]` section of `ART.INI` or `ARTFS.INI`, matched in any letter case. The game plays the registered name with `.VQA` appended, so a custom movie plays once its name is registered there ([registering a movie](/formats/vqa/#registering-a-movie)).

A name that is not registered, `<none>` included, leaves the setting unchanged. The campaign keeps a movie that an earlier battle file set for it, or has none and uses the `CD=` fallback.

When no file with the configured name is found, the introduction is skipped and the mission continues to its briefing. It does not fall back to `INTR<n>.VQA` or `INTRO.VQA`.

Keep names registered in `[Movies]` to fifteen characters or fewer. A longer name overruns the buffer the filename is built in when the movie plays; [VQA video](/formats/vqa/) describes the overrun.
