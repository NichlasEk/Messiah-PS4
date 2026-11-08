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
- Six synthetic tests pass. All 122 TGA images decode with local Pillow.
- Next: trace 3DX/DCR loader code and identify static geometry for a PC viewer.
  Animation payloads, proprietary textures and the script VM remain undecoded.
- Keep original assets/scripts/executables local. Stage explicit project files.
- Use the public ScummVM checkout as a reference, not its private history.
- No console connection or package installation was attempted.
