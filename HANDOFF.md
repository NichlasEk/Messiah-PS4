# Messiah-PS4 handoff

Initial research scaffold, 2026-11-08. No engine or PS4 build yet.

- Separate repository; parent and sibling worktrees left unchanged.
- `tools/inventory.py` inventories local data without execution or extraction.
- `docs/INVESTIGATION.md` records source leads, graphics candidates and gates.
- Original game installation is still needed; user was asked for its location.
- Next: run inventory on that installation into ignored `artifacts/`, inspect
  actual format families and PE imports, then choose one asset decoding target.
- Keep original assets/scripts/executables local. Stage explicit project files.
- Use the public ScummVM checkout as a reference, not its private history.
- No console connection or package installation was attempted.
