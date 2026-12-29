---
format_id: ini-syntax
title: INI syntax
summary: Defines the section, key, value, and comment syntax accepted by the OpenTS INI parser.
kind: syntax
applies_to:
  - OpenTS INI files
source_files:
  - code/ini.cpp
  - code/ccini.cpp
---

A section begins with `[`, ends at the first `]`, and is named by the text between them. An assignment uses the first `=` to separate its key from its value. Whitespace around the key and around the value is removed.

```ini title="example.ini"
[General]
Name=Example ; text after the semicolon is a comment
```

Section and key names are case-sensitive: `[GAPOWR]` and `[gapowr]` are different sections, and `Strength=` does not set `strength`.

A semicolon starts a comment that runs to the end of the line, wherever it appears, so a value cannot contain one.

These lines are ignored:

- lines before the first section;
- lines without `=`;
- assignments with an empty key or an empty value.

An empty value therefore cannot clear a value that an earlier file set.

Text is UTF-8, and a byte order mark at the start of a file is ignored. A line that is not valid UTF-8 is read as Windows-1252, so a file written in that code page keeps its accented characters. When the game saves an INI file, it writes UTF-8 without a byte order mark.

A line may be any length. When a setting stores its value in fixed-size storage, the value is cut to fit, and the debug log records the cut once per key.

## Line breaks in text

An at sign (`@`) starts a new line in the text of a sidebar or map tooltip, a mission's written briefing, and the map selection screens. Write `\@` to print an at sign there, and `\\` to print a backslash. Any other backslash prints as written. For example, `Drop at LZ\@2@Hold` prints `Drop at LZ@2` and then `Hold` on the next line, and `C:\\@Next` prints `C:\` and then `Next`. In a tooltip or a written briefing, each at sign starts its own line, so `Ready.@@Fire.` leaves a blank line between `Ready.` and `Fire.`.

The rule covers everything those places print, such as a unit's name in its tooltip. The same text shown anywhere else, such as a name under a cameo, prints `@` and `\` as written.

## Repeats and later files

A repeated section header continues the section already read, and a repeated key replaces the value read earlier. The same happens when a file is loaded on top of an earlier one. A section the earlier file lacks is added, and an existing section gains or replaces keys. With Firestorm enabled, for example, `ARTFS.INI` is loaded on top of `ART.INI`.

A replaced key moves to the end of its section. This changes its position in a section read in order, such as a type list.

A repeat within one file is written to the debug log with the file, section and key. The log does not show a value that a later file replaces, so check the later files to find which one set a value.

## Section inheritance

A section can name parent sections in its `$Inherits` entry. The value is a comma-separated list of section names:

```ini title="rules.ini"
[Vehicle]
Strength=400
Armor=heavy

[Tank]
$Inherits=Vehicle
Owner=GDI
```

Here `[Tank]` reads `Strength` and `Armor` from `[Vehicle]`, and its own `Owner` stays local. When a key is missing from the child section, the game searches the parents from left to right and returns the first value it finds. The search is depth first: the whole `$Inherits` chain of the first parent is searched before the second parent.

A value written in the child always wins over every parent. A parent entry with an empty value counts as missing. If no section in the chain has a value for the key, the read uses its default. Names stay case sensitive, including `$Inherits` and the parent section names. Spaces around the commas are ignored, and a parent section that does not exist is skipped.

A section already on the current lookup chain is skipped, so cycles end the search. A lookup also stops after 32 sections, counting the section named in the read (`INIClass::MAX_INHERIT_DEPTH`), and treats a key found only further down as missing.

Inheritance applies to every read made through `INIClass`: both `Get_String` overloads, `Get_Int`, `Get_Hex`, `Get_Float`, `Get_Bool`, `Get_Point`, `Get_Rect`, `Get_ClassID` and `Is_Present(section, key)`, together with the `CCINIClass` readers that call them. `Is_Present(section)` with no key still checks only whether that section exists. `Find_Entry` returns the entry from whichever section supplied the value.

Inheritance does not copy entries between sections. `Section_Count`, `Entry_Count`, `Get_Entry` and `Save` see only the entries stored in each section, and the `$Inherits` line is an ordinary entry of the child, so it appears in the child's entry list and is saved with it. A loop that walks a section's entries, such as a type list, a `[Tutorial]` section, a map briefing or an object list, therefore sees only the entries written in that section and does not receive the parent's keys.

Writes through `Put_String` and the other `Put_` functions go only to the named section and never modify a parent. Adding a key to a child overrides the parent; removing it exposes the parent's value again. Changing or removing `$Inherits` changes the next read immediately, because inheritance is resolved from the current entries on every read and nothing is cached when a section is loaded or rebuilt.

The saved bytes of an INI file and the message digest computed from them cover the stored entries only, so inheritance does not copy parent keys into the file or change its digest for unchanged input. Once read, an inherited value is an ordinary value: it feeds the game state, the rules checksum and the start-state comparison the same way a value written directly does.

## Malformed values

What happens to a value the game cannot read depends on the kind of value its key expects.

| Kind of value | How it is read | When it cannot be read |
| --- | --- | --- |
| Yes or no | By its first character, in either case. `Y`, `T` or `1` means yes; `N`, `F` or `0` means no. `On` is not recognized. | The setting keeps its default. |
| Whole number | From its leading digits, so `12abc` reads as `12`. A value that starts with `$` or ends in `h`, in either case, is read as hexadecimal instead, so `$10` and `10h` both read as `16`. | The value reads as `0`. A value read as hexadecimal keeps the default when no hexadecimal digit starts the number, as in `$G` or `high`. |
| Decimal number | From the start of the value, so `1.5x` reads as `1.5`. A percent sign anywhere in the value divides the number by 100, so `50%` reads as `0.5`. | The setting keeps its default. |
| Point, offset, vector, color or rectangle | As two, three or four comma-separated numbers, as the key requires. Spaces around the commas are allowed, and anything after the last number is ignored. | The setting keeps its default; no part of the value is kept. |

A decimal number cannot be read when the value does not start with a number. A group of numbers cannot be read when it has fewer numbers than the key requires, or something other than a number where one is expected. For these two kinds, the debug log records the file, section, key and value.

An omitted key is not malformed: it reads as its default.
