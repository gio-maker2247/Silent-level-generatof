# Silent Level Generator

A Geode mod prototype for creating harder, human-verifiable variants of existing Geometry Dash levels while preserving their identity.

## Intended workflow
1. Search for an existing level by name; show matching creators and level IDs so the user confirms the exact source.
2. Analyse its object layout, triggers, portals, speed/gravity changes, song timing, and decoration.
3. Create a separate harder variant. Never overwrite the original.
4. Refine the original visual identity: palette, motifs, composition, glow, depth, texture, and readability.
5. Run structural checks for collisions, impossible transitions, missing support, unsafe object IDs, and timing constraints.
6. Save as a new level, e.g. `[Silent] Original Name`.

## Proposed menu
- Original Level search field + Search results
- Difficulty: Hard / Extreme / Silent
- Gameplay: Preserve route / Remix route
- Decoration: Preserve style / Refine / Full enhancement
- Analyse, Generate Silent, Verify, Cancel

## Rules that are part of the design
- A name can match multiple levels: confirm creator and level ID.
- Never edit the original level in place.
- Never claim a level is verified just because static checks pass. Automated checks and successful playtesting must be reported separately.
- Frame-perfect timings are allowed only when actually possible; no fake impossible gameplay.
- If a source level cannot be accessed or safely parsed, explain why instead of generating a random substitute.
- Preserve original object IDs and use valid Geometry Dash objects; avoid arbitrary IDs that can crash the game.

## Build status
The first Android build is a UI/bootstrap milestone, not the finished generator. The real level parser, conversion engine, decoration engine, and verification system are separate milestones and must be implemented and tested before the mod claims to perform them.

## Milestones
- [x] Product scope and non-destructive design rules
- [ ] Android64 build pipeline
- [ ] In-game menu and level search
- [ ] Safe source-level retrieval and local copy
- [ ] Structural analyser
- [ ] Gameplay transformation engine
- [ ] Decoration refinement engine
- [ ] Verification and honest report
- [ ] Android end-to-end testing

GitHub Actions uses the official Geode build action to produce an Android64 `.geode` artifact. Compatibility is determined by the actual build and target device, not assumed from the filename.
