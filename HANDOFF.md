# Messiah-PS4 handoff

Initial research scaffold, 2026-11-08. No engine or PS4 build yet.

- Separate repository; parent and sibling worktrees left unchanged.
- `tools/inventory.py` inventories local data without execution or extraction.
- `docs/INVESTIGATION.md` records source leads, graphics candidates and gates.
- User supplied `media/setup_messiah.exe`; Inno Setup 5.2.3 extraction completed
  successfully into `media/extracted/` without running the installer.
- Game root: `media/extracted/app`; inventory: `artifacts/inventory.json`;
  original installer SHA-256: `artifacts/installer.sha256`. All remain local.
- IDX/DTA and SCN readers now validate all supplied files; see `docs/FORMATS.md`.
- Local evidence: `artifacts/formats.json`, `artifacts/pe-imports.txt`.
- Eighteen synthetic tests pass. All 122 TGA images decode with local Pillow.
- 3DX local-space geometry reader and PC preview/OBJ exporter implemented.
  All 319 files pass structural checks; see `docs/3DX.md`.
- Preview: `artifacts/duct03x.png`; mesh: `artifacts/duct03x.obj`.
  Corpus evidence: `artifacts/3dx-validation.json`.
- Initial transforms, UVs and embedded 8-bit textures implemented; see
  `docs/TEXTURED-SETS.md`. All 319 files parse to EOF with valid material refs.
- Large textured preview: `artifacts/acs02-set/preview.png` (two external
  placeholders); simpler full embedded case: `artifacts/acs08-set-v2/preview.png`.
- `tools/view_set.py` exports OBJ/MTL/PNG; derived assets remain local.
- Next: original-game comparison, camera/up axis, UV orientation/transparency,
  then interactive navigation. No PS4 integration yet.
  DCR actors, animation payloads, proprietary textures and script VM remain undecoded.
- Keep original assets/scripts/executables local. Stage explicit project files.
- Use the public ScummVM checkout as a reference, not its private history.
- No console connection or package installation was attempted.
