# Smoke Tests — Labcraft

The **15-minute manual gate** run before any build is declared healthy.
Advisory for Config/Data stories; required by `/smoke-check` (BLOCKING for
build-health gates per `.claude/docs/coding-standards.md`).

## How to run

```
"<UE root>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "<abs path>/Labcraft.uproject" \
  -game -nullrhi -unattended -stdout -ExecCmds="Quit"
```

## Checklist

1. Editor launches without fatal errors in log
2. Project loads to default map / empty level
3. Game mode starts (`-game`), no crash on load
4. No shader compile errors in stdout
5. No missing plugin errors
6. Frame rate ≥ 60 FPS in empty scene (performance budget)
7. Save/load round-trip (once save system exists)
8. Clean shutdown, exit code 0

Record results in `production/qa/smoke-<date>.md`.
