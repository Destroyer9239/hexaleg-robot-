# Hexapod handoff — updated 2026-09-22

## 2026-12-27: README, tests on every system, CI

README is now short; the full text moved to `docs/REFERENCE.md` with its garbled characters fixed. `test/run_host_tests.py` uses the system C++ compiler when ziglang is not installed, so it also runs on Linux and Mac. Windows with ziglang keeps the same command as before, but that path was NOT rerun. `.github/workflows/test.yml` runs the host tests on Linux. Host tests PASS on Linux. No firmware changed; no Wokwi run.

## Current checkpoint

LATEST FIX: user log showed WALK FORWARD then WALK STOP/Returning to STAND, without Gait phases. A regression requiring FL lift within 200 simulated ms reproduced the unnecessary 1400 ms no-op centering delay. Leg::moveAt now skips unchanged poses; walkForward starts the first phase immediately when centered and reports centering when necessary. Regression and full controller host suite PASS. Firmware rebuild SUCCESS: 290573 bytes flash, 20208 bytes RAM. Wiring/artifact validator PASS. Actual updated Wokwi motor movement still requires user acceptance; no screen automation used. User must hold W continuously with circuit focus, or send serial walk + Enter then stop + Enter. Restart Wokwi to load rebuilt firmware.

Repository: `C:\Users\ronan\Desktop\hexaleg-robot-`.
V0.3 implementation COMPLETE; final build and headless tests PASS. Manual Wokwi hold-W acceptance remains unverified. FINAL PlatformIO build SUCCESS (290573 bytes flash, 20208 bytes RAM); wiring test passes including GPIO39 W button. Host tests compiled and executed successfully. README includes hold-W instructions, current roadmap and headless test commands. No screen tools were used for this walking request. User authorized committing and pushing this checkpoint on 2026-09-22.

New files: AGENTS.md (persistent continuity rules), include/Gait.h (six-phase tripod pose generator), include/WalkButton.h (edge debounce). Hexapod now starts/stops an alternating tripod gait; release lowers legs before centering. main.cpp polls GPIO39 with INPUT_PULLUP and adds serial walk/stop. diagram.json adds one W-key-bound momentary pushbutton on GPIO39/GND. RobotConfig holds gait amplitudes/durations and input configuration. Wokwi's official pushbutton docs confirm key down/up semantics when the diagram is focused: https://docs.wokwi.com/parts/wokwi-pushbutton .

## Existing implementation

- ESP32-S3 DevKitC-1; PlatformIO `espressif32@7.1.3`; Arduino 2.0.17; UART0 115200.
- Six named Leg instances coordinated by Hexapod; smooth interpolation; per-joint neutral, limits, pulse endpoints, offset, inversion.
- GPIO C/F/T: FL 4/5/6, ML 7/8/9, RL 10/11/12, FR 13/14/15, MR 16/17/18, RR 21/1/2. Right joints inverted.
- Shared timer-driven software PWM on timer 0 (20 us ticks, 50 Hz) replaces V0.1 ESP32Servo because S3 LEDC has only eight channels and Wokwi does not support MCPWM. Simulation backend, not physical timing validation.
- Serial: help, status, stand, center, crouch, up, down, test, test FL/ML/RL/FR/MR/RR. No endless startup demo.
- Tripod A: FL/MR/RL; B: FR/ML/RR.

## Verified evidence before walking work

- PlatformIO build SUCCESS; firmware.bin and firmware.elf exist at paths in wokwi.toml.
- `test/validate_config.py` passes 18 unique permitted pins and all servo signal/power/ground wiring.
- Wokwi WAS run for V0.2: boot, 18 joints initialized, READY; crouch visibly moved servos; `test FL` completed; status during FR movement showed only FR moving.
- Full six-leg test was interrupted/restarted across usage limits. FL/ML/RL/FR completion observed in earlier run, MR started; final all-six completion was NOT captured. Do not claim it passed.
- Latest rerun reached FR; user interrupted to request walking. Do not depend on any running UI session.
- No walking runtime verification yet.

## V0.3 verified evidence

- Final `.venv` PlatformIO build SUCCESS, firmware.bin and firmware.elf verified by the wiring/artifact script. No firmware compiler errors.
- `test/validate_config.py` PASS: 18 distinct permitted servo pins, each signal/power/ground connection, separate GPIO39 button pin, W key binding, button contacts, firmware/ELF files.
- `test/run_host_tests.py` PASS: compiled real Leg.cpp, Hexapod.cpp and main.cpp with fake GPIO, clock, Serial and PWM sink. Checked all six gait phases over two cycles, exactly three lifted legs or all six down, support/swing direction, angle bounds, debounce and millis rollover, startup/18 outputs, hold-W and release, serial walk/stop, held-key override/rearm, left/right inversion, crouch/up/down/stand, full six-leg diagnostics, overlong commands, unknown leg and help/status.
- Host compiler: ziglang 0.16.0 in .venv, target x86_64-windows-gnu. Initial libc++ compilation emitted upstream nullability warnings; it completed successfully. Runner now captures compiler output in `.pio/host-tests/compile.log`; first run on a fresh machine may take several minutes.
- These host tests do not measure the ESP32 timer ISR, real PWM jitter, or Wokwi key delivery. V0.3 has NOT been run in Wokwi by the assistant. Historical V0.2 UI evidence above is separate.

## Use it now

Open this repository in VS Code. Build with PlatformIO if needed, then F1 -> Wokwi: Start Simulator. Close/reopen an old simulator tab if it has not reloaded the new diagram/button. Wait for READY, click the circuit background, hold W, and release W to stop. W must have circuit focus, not serial focus. Alternatively hold the green button, or use serial `walk` / `stop`. Release first lowers the legs for 450 ms, then centers them. A walk from neutral starts its first lift immediately; non-neutral poses first center over 1400 ms. Default gait cycle is 3 simulated seconds; Wokwi may run slower than wall time.

If keyboard focus is lost while holding W, refocus and release/click the button or use serial stop. Do not Ctrl-click the button (Wokwi sticky mode). No global keyboard listener was added.

## Build and files

Use `.\.venv\Scripts\python.exe -m platformio run` then `.\.venv\Scripts\python.exe test/validate_config.py`.
The .venv uses x64 Python: ARM64 Python failed to compile esptool's cryptography dependency (missing MSVC linker). Git-ignored `.vscode/settings.json` points PlatformIO to the working venv.
Code: include/Leg.h, Pose.h, RobotConfig.h, Hexapod.h, ServoOutput.h; src/Leg.cpp, Hexapod.cpp, ServoOutput.cpp, main.cpp. README documents architecture/commands/power/calibration. diagram.json has 18 servos. Firmware paths: `.pio/build/esp32-s3-devkitc-1/firmware.bin` and `.elf`.
Git publication checkpoint: user authorized initial commit and push to origin/main (https://github.com/Destroyer9239/hexaleg-robot-.git). Remote was empty at inspection. Initial implementation commit 2fc168e successfully pushed to origin/main on 2026-09-22. This documentation follow-up records the successful publication; verify git status and remote when resuming. Local .venv, .pio and machine-specific VS Code settings are excluded. V0.1 snapshot is outside repo at `C:\Users\ronan\AppData\Local\Temp\hexapod-v01-before-v02`.

## Next steps

1. User/manual Wokwi acceptance: verify hold W starts alternating tripods, release lowers/centers, and press again restarts. Confirm all 18 arms participate over a complete cycle. This does not prove physical locomotion.
2. If a problem is reported, inspect files and reproduce using headless tests first. Only change or rebuild what is necessary. Preserve the working x64 Python setup.
3. Future development: geometry-aware leg poses, foot trajectories, then inverse kinematics/physical driver planning. Do not add these without user direction. Wokwi currently shows separate servo arms rather than a 3D robot translating on terrain.

## Copy/paste continuation prompt

> Continue the hexapod project in C:\Users\ronan\Desktop\hexaleg-robot-. Initial implementation commit 2fc168e is published on GitHub origin/main. Read AGENTS.md and HANDOFF.md first, inspect current files and Git status, and preserve the working ESP32-S3/PlatformIO/Wokwi setup and x64 .venv. V0.3 hold-W tripod angle walking is implemented. Latest user bug: WALK FORWARD/STOP without movement. Removed unnecessary 1400 ms neutral-start delay; 200 ms lift regression now passes. Restart Wokwi and verify actual motors move while W is continuously held (or serial walk); the firmware build, wiring checks and real-controller host tests passed. Actual V0.3 Wokwi hold/release behavior is still a manual acceptance check, not verified evidence. Prefer CLI/files/tests over screen automation. If continuing after an interruption, compare the current files with this checkpoint before assuming what remains. Update HANDOFF.md before substantial edits, after every implementation/build/test milestone, and at handoff; keep this prompt current. Commands: .\.venv\Scripts\python.exe -m platformio run ; .\.venv\Scripts\python.exe test/validate_config.py ; .\.venv\Scripts\python.exe test/run_host_tests.py. Follow the user's latest request and the Next steps above; do not redesign or repeat completed work unnecessarily. No commit/push without permission. No claim of physical walking or Wokwi testing without evidence. Keep a concrete checkpoint saved if usage limits interrupt work.
