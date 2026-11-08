# Initial technical investigation — 2026-11-08

Update: the user has since supplied an installer. See [verified local format
observations](FORMATS.md) for the subsequent results; the initial search status
below is historical.

## Evidence and limitations

The project directory was initially empty; a separate Git repository was
initialized rather than modifying the parent repository. GitHub account
NichlasEk and the existing port repositories were checked live.
No Messiah installation was found in the initial filename search of the home
and Kingston1TB trees. Hidden/unsearched locations remain possible. No original
assets or executables have been analysed, so no archive layouts, VM opcodes,
model formats or runtime feasibility are claimed as established.

## Primary leads

- [GOG](https://www.gog.com/en/game/messiah) lists the Windows game and DRM-free
  offline installation. Ownership/download has not been verified.
- [Messiah-DebugMenu](https://github.com/AdrielXXO/Messiah-DebugMenu) is an actual
  mod repository with MessiahScripts and a compiled Messiah.cmp. Its author
  describes recompilation through the original executable using `+C`.
  Treat this as a version-dependent experiment to reproduce in a copy of a
  legitimate installation; it is not an independent compiler or engine source.
  No code or game scripts were copied from it.
- [GDC 1998 session](https://www.gdcvault.com/play/1016397/Messiah-What-You-May-or)
  identifies Dave Perry and Michael Persson of Shiny as speakers on the engine.
  The session listing was verified; the video was not analysed.

The [TalonBrave technology analysis](https://talonbrave.info/files/documents/messiah_technology.pdf)
is a useful secondary research index. It points to character deformation and
adaptive tessellation, world portals/tiles, and scripting. Its author explicitly
marks several interpretations as uncertain. Use its original references as leads,
not a binary format specification. The older uncertainty around recompilation
should be revisited against the mod author's newer claim above.

No complete public Shiny Messiah engine source was identified in this search.
This is a search result, not proof that none exists.

## Existing graphics and platform candidates

Inspected local source/documentation; these are reuse candidates, not dependencies
already integrated or new hardware validation.

| Repository / inspected revision | Useful reference | Boundary |
| --- | --- | --- |
| [Doom3-Ps4](https://github.com/NichlasEk/Doom3-Ps4), ca02c5b8b0ffcc5a162f21b9f0c46a98ded4e125 | `thirdparty/ps4-native`, `docs/VULKAN_UPGRADE.md`: OpenOrbis native graphics and shader pipeline | Inspect exact component licenses and supported features; do not assume full modern Vulkan conformance |
| [SeriousSamPS4](https://github.com/NichlasEk/SeriousSamPS4), fb875812ea43f8a0d5d0245076a3d773456efd34 | `cmake/openorbis.cmake`, build/package scripts, external data layout | Platform integration reference; Serious Engine does not understand Messiah assets |
| [ScummVM-PS4](https://github.com/NichlasEk/ScummVM-PS4), public checkout 94917dfabc21f9416e53c6778566de551c06de1e | `compat/ps4gl` graphics compatibility approach | Review public source and each license before reuse; preserve separate private build history |

The local original ScummVM checkout points to a private history repository;
use the separate public checkout for publishable references. No sibling files
were changed or vendored. Engine-level GPL code and separately licensed graphics
components must be evaluated individually before choosing this project's license.

Recommended direction: native runtime research with an independent asset reader,
then a small PC viewer, then the PS4 graphics backend. Prioritize correct geometry,
UVs, animation and lighting before visual enhancements. A graphics backend alone
cannot recreate possession, AI, collision or the script engine.

Binary translation remains a fallback investigation, not a shortcut: establish
executable architecture/imports first, then quantify Win32, Direct3D/Glide, audio,
threading and exception requirements. No compatibility layer has been selected.

## Next milestones and acceptance criteria

1. Inventory a legitimate installation: filenames, sizes, SHA-256, PE machine,
   script candidates and unknown container families. Preserve an untouched copy.
2. Examine actual headers and executable imports locally. Identify one texture
   container with bounds-checked offsets; validate every assumption on multiple
   files. Do not assign structures from extensions alone.
3. Study supplied script syntax and engine calls. Reproduce a tiny script change
   through the original compiler in an isolated installation if supported.
   Compare compiled outputs before proposing a VM or interpreter architecture.
4. Decode one mesh plus texture on PC; compare against the original game.
   Resolve deformation/tessellation and animation before promising visual parity.
5. Decide whether a runtime is practical using measured format coverage and
   engine-call coverage. If viable, bring up one static scene on PS4.
6. Add one character, camera/collision and a possession interaction. Only then
   expand gameplay. Keep host tests, emulator rendering, delivery and physical
   PS4 gameplay as distinct evidence gates.

Current verification covers only the inventory tool with synthetic data. There
is no Messiah rendering, emulation result, console test or playable release.
