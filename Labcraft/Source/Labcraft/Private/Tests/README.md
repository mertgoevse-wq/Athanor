# Labcraft — Unreal Test Root

Code here **is** compiled by UnrealBuildTool. Tests anywhere outside
`Source/<Module>/` are never built ("No automation tests matched").

- Naming: `F<System><Scenario>Test` — one class per test, because each
  `IMPLEMENT_SIMPLE_AUTOMATION_TEST` defines its own class
- Test name: `Labcraft.<System>.<Scenario>` (`commands.test` filters `Labcraft.`)
- Guard everything with `#if WITH_DEV_AUTOMATION_TESTS`
- Flags: `EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter`

Run:

```
"<UE root>/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "<abs path>/Labcraft.uproject" \
  -ExecCmds="Automation RunTests Labcraft.; Quit" -unattended -nullrhi -stdout
```
