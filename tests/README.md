# Labcraft — Test Infrastructure

Engine: **Unreal Engine 5.4** (Automation Spec framework).

> **Engine constraint:** Unreal compiles only code under `Source/<Module>/`.
> `tests/unit/` and `tests/integration/` exist for documentation and
> engine-agnostic test plans, but **executable tests live under the Unreal
> test roots** — code placed in `tests/` is never compiled by UBT:
>
> | Module | Test root |
> |---|---|
> | Labcraft | `Source/Labcraft/Private/Tests/` |
> | LabcraftReactionEngine | `Source/LabcraftReactionEngine/Private/Tests/` |
> | LabcraftEditor | `Source/LabcraftEditor/Private/Tests/` |

## Running tests

From `project.yaml` (`commands.test`):

```
"<UE root>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "<abs path>/Labcraft.uproject" \
  -ExecCmds="Automation RunTests Labcraft.; Quit" -unattended -nullrhi -stdout -FullStdOutLogOutput
```

- `Labcraft.` runs the whole `Labcraft` test suite; replace with
  `LabcraftReactionEngine.` or a specific spec name to scope a run.
- `-nullrhi` runs headless; `-unattended` disables prompts.

## Naming conventions

- Unit test class: `F<ModuleName><SystemName>Test` (e.g. `FLabcraftReactionKineticsTest`)
- Integration test class: `F<ModuleName><SystemName>IntegrationTest`
- Register with `IMPLEMENT_SIMPLE_AUTOMATION_TEST` / `IMPLEMENT_COMPLEX_AUTOMATION_TEST`
- Determinism required: no random seeds, no time-dependent assertions
  (`.claude/docs/coding-standards.md`)

## Directory map

```
tests/
  smoke/          # 15-minute manual critical-path gate (see smoke/README.md)
  README.md       # this file

Source/<Module>/Private/Tests/   # compiled Automation Spec tests
production/qa/evidence/          # retained screenshots, manual sign-off records
```

## Gates

| Story type | Evidence | Blocking? |
|---|---|---|
| Logic | Automation Spec unit test passes | BLOCKING |
| Integration | Integration test OR documented playtest | BLOCKING |
| Visual/Feel | Retained screenshot + lead sign-off | BLOCKING |
| UI | Retained screenshot per touched screen | BLOCKING |
| Config/Data | Smoke check pass | ADVISORY |
