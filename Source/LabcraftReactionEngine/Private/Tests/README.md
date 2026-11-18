# LabcraftReactionEngine — Unreal Test Root

Kinetics, thermodynamics, equilibrium, spectral synthesis and solver tests live here.

- Naming: `F<System><Scenario>Test`, test name `Labcraft.<System>.<Scenario>`
  (the `Labcraft.` filter from `commands.test` is a substring match, so these
  run with the main suite)
- Guard with `#if WITH_DEV_AUTOMATION_TESTS`
- Determinism is mandatory: fixed seeds, no wall-clock assertions
  (see `design/gdd/reaction-engine.md` §8 acceptance criteria)
