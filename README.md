# Silent Level Generator

Android64 Geode mod for Geometry Dash 2.2091.

## Current implemented feature
- Adds **SILENT GENERATOR** to the selected level's information screen.
- Checks that local level data is available.
- Creates a separate editable level named `[Silent] Original Name`.
- Copies the source level data into that new level and opens the copy in the editor.
- Does not intentionally modify the source level.

## Important limitation
This build creates a working independent copy. It does **not yet** automatically redesign gameplay, increase difficulty, refine decoration, or prove that a generated level is playable. Those features require a separate transformation engine and real in-game testing. The button must not be described as a completed automatic Silent conversion until those systems exist.

## Build
GitHub Actions builds the Android64 Geode package using the official Geode build action.
