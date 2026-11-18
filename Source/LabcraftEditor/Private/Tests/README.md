# LabcraftEditor — Unreal Test Root

Editor-only tooling tests (data importers, registry validators, asset checks).

- Naming: `F<System><Scenario>Test`, test name `Labcraft.<System>.<Scenario>`
- These compile only into the editor target; use
  `EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter`
