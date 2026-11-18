# Unreal Engine — Version Reference

| Field | Value |
|-------|-------|
| **Engine Version** | Unreal Engine 5.8 |
| **Project Pinned** | 5.4 (target) / 5.8 (reference) |
| **Installed at pin time** | 5.4.4 (Changelist 35576357, Branch ++UE5+Release-5.4, Promoted Build) — Probed 2026-11-17 via `/setup-engine` §3 |
| **Release Date** | June 2026 (5.8.0); latest hotfix 5.8.3, September 2026 |
| **Project Pinned** | 2026-10-17 |
| **Last Docs Verified** | 2026-10-18 (Iris status in `modules/networking.md`, MegaLights in `modules/rendering.md`); 2026-10-17 (release timeline, 5.8 release notes, and the 5.8 changes recorded in this directory); 2026-02-13 (rest of directory, written against 5.7) |
| **LLM Knowledge Cutoff** | May 2025 |

## Knowledge Gap Warning

May 2025 is a floor for every model the studio runs on: a newer model may know more, but check this folder first.

The LLM's training data likely covers Unreal Engine up to ~5.3. Versions 5.4
through 5.8 introduced significant changes that the model does NOT know about
(5.4 and 5.5 predate the cutoff but are not reliably covered). Always
cross-reference this directory before suggesting Unreal API calls.

## Installed-Version Gap Warning

The warning above is one-directional — it covers the **model** knowing less than
this pin. The reverse gap is real and `/setup-engine` §3 creates it deliberately
("pin the newer one and upgrade later"): this reference can sit **ahead of the
installed editor**, and an agent citing it correctly then emits APIs that do not
compile locally. **Check `Installed at pin time` above before trusting a
version-qualified claim** — `NOT DETERMINED` means the gap is unknown, not absent.

## Project Target Note

**This project targets Unreal Engine 5.4 for development.** The reference docs
are pinned to 5.8 and include all changes from 5.4 onward. When implementing
for 5.4, ignore 5.5+ features (MegaLights, Substrate production-ready, PCG
production-ready, Iris, Lumen Lite, Mesh Terrain, MCP Server). Substrate is
Beta in 5.5, PCG is Beta in 5.5. Legacy material system and old PCG API are
still available in 5.4.
