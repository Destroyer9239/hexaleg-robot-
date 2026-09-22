# Project continuity

- Read `HANDOFF.md` before working on this project.
- Keep `HANDOFF.md` current: update before substantial edits, after each implementation/build/test checkpoint, and before ending or handing off. Record unfinished work immediately; do not wait until the end of a long run.
- Include a ready-to-paste continuation prompt for Claude or any other coding agent in the handoff. Separate verified results from planned or untested behavior.
- Prefer filesystem, CLI, automated tests, and documentation over screen automation. Do not use the user's screen unless necessary and authorized.
- Preserve the working ESP32-S3 PlatformIO/Wokwi setup and the Windows ARM x64 Python workaround. Build using `.\.venv\Scripts\python.exe -m platformio run`.
- Do not commit or push without an explicit request. Check tracked and untracked files when reviewing repository state.
- Simulation poses and gait are not physically validated. Real servos need a separate supply and common ground.
