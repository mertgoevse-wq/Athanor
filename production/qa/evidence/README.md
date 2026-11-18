# QA Evidence Directory

This directory stores **retained screenshots and manual test sign-off records** required for Visual/Feel and UI story types.

## Purpose

- **Blocking gate** for Visual/Feel and UI stories (per Testing Standards in `.claude/docs/coding-standards.md`)
- Screenshots must **remain on disk** when a story is closed
- A screenshot captured and discarded is an assertion, not evidence

## Naming Convention

```
<story-id>_<description>.<ext>
```

### Examples

- `RE-001_reaction_yield_visual.png`
- `UI-042_inventory_screen_hover_state.png`
- `VFX-015_explosion_particle_effect.webp`

## Requirements

| Story Type | Required Evidence | Gate Level |
|------------|-------------------|------------|
| Visual/Feel (animation, VFX, feel) | Retained screenshot + lead sign-off | BLOCKING |
| UI (menus, HUD, screens) | Retained screenshot of each screen touched | BLOCKING |

## Notes

- Use PNG for crisp UI screenshots, WebP for VFX/animation frames
- Include the story ID so evidence is traceable to requirements
- Lead sign-off should be recorded in a companion `.txt` or noted in the story closure
- This directory is **gitignored** (ephemeral evidence, not versioned)