# Hexapod robot - V0.3: hold-W tripod simulation

Six named 3-DOF legs and 18 simulated servo joints, now with a hold-W tripod angle gait. The existing smooth interpolation, calibration and serial diagnostics are retained. Inverse kinematics and physical walking validation remain future work.

## Hold W to walk

Build, start Wokwi, and wait for READY. **Click a blank area of the circuit to give the diagram keyboard focus, then hold W. Release W to stop.** The green virtual button on GPIO39/GND uses INPUT_PULLUP and Wokwi's documented key press/release binding. No Enter or keyboard-repeat settings are needed. It also works by pressing/holding the virtual button with the mouse. Avoid Ctrl-click, which makes Wokwi buttons sticky.

W is local to the focused circuit, not a global keyboard hook. If focus is lost while holding W, refocus and release/click the button or send `stop` through serial. Typing W into the serial terminal does not provide key-release information. Serial `walk` starts continuous motion; `stop` lowers and stops. Other pose/test commands override walking; if W remains held, release and press it again to restart.

The gait alternates A (FL/MR/RL) and B (FR/ML/RR): lift, swing forward while the supporting tripod sweeps backward, lower, then swap. Coxa moves during swing; femur/tibia lift and lower. Each phase uses smooth interpolation. Defaults: 3-second cycle; immediate first lift when already centered (otherwise center first), stride +/-18 degrees, lift 15 degrees. Release lowers the legs over 450 ms before returning to standing. Configure these in RobotConfig.h.

This is a servo-angle walking demonstration. Wokwi shows 18 servo arms, not a mechanically connected spider translating over terrain. No geometry or foot-contact model is claimed. No breadboard or additional servo driver is needed for this simulation.

[Wokwi keyboard-button documentation](https://docs.wokwi.com/parts/wokwi-pushbutton)

If the log shows WALK FORWARD followed by WALK STOP without any Gait lines, the button was released before a gait phase started. The startup-delay fix skips centering when already neutral. Stop/restart the simulator after rebuilding. Hold W continuously in the circuit, or enter `walk` in the serial terminal and press Enter for continuous motion; enter `stop` to stop.

## Continuity and tests without screen control

Read **HANDOFF.md** when switching assistants: it contains checkpoint status, test evidence, unfinished work, and a ready-to-paste Claude/AI continuation prompt. AGENTS.md requires updates before substantial edits, after implementation/build/test milestones, and at handoff. An abrupt shutdown can still occur between checkpoints, so inspect current files too.

```powershell
.\.venv\Scripts\python.exe -m platformio run
.\.venv\Scripts\python.exe test/validate_config.py
.\.venv\Scripts\python.exe -m pip install ziglang==0.16.0
.\.venv\Scripts\python.exe test/run_host_tests.py
```

Host tests compile the actual Leg, Hexapod, gait and parser with fake GPIO, PWM sink, clock and Serial. They exercise phases, support groups, bounds, debounce/rollover, hold/release, overrides, inversion, poses and diagnostics. They do not measure ESP32 interrupt timing or verify Wokwi keyboard delivery. The test compiler is isolated in .venv.

## Tools and quick start

Install VS Code, Git, **PlatformIO IDE** (`platformio.platformio-ide`), and **Wokwi Simulator** (`wokwi.wokwi-vscode`). Extension recommendations are included. Wokwi requires an activated license/trial; follow its prompts if this machine has not been activated.

1. Open this repository **folder** in VS Code (the folder containing `platformio.ini`).
2. Let PlatformIO finish initializing and downloading its packages.
3. Run **PlatformIO: Build** from the command palette, or use the PlatformIO status-bar checkmark. Select environment `esp32-s3-devkitc-1` if asked.
4. Confirm the build reports **SUCCESS**.
5. Press **F1**, choose **Wokwi: Start Simulator**.
6. Wait for `HEXAPOD ROBOT / V0.3`, `18 joints initialized`, and `READY`. Focus the Wokwi serial terminal, type `help`, and press Enter. No endless demo runs at startup.
7. Stop/restart Wokwi after rebuilding changed firmware. Editing the C++ alone does not rebuild it.

Terminal alternatives, from this folder:

```powershell
pio run -e esp32-s3-devkitc-1
```

On this Windows ARM machine, use the project's x64 Python environment. ARM64 Python cannot install the pinned esptool cryptography dependency without additional native build tools. The local, Git-ignored `.vscode/settings.json` selects this Core for the PlatformIO extension; reload VS Code after changing it. If the project moves, update its `platformio-ide.customPATH`.

```powershell
.\.venv\Scripts\python.exe -m platformio run -e esp32-s3-devkitc-1
```

For a fresh standalone CLI install on Windows ARM, create `.venv` using an x64 Python interpreter (`<x64-python> -m venv .venv`), then run `.\.venv\Scripts\python.exe -m pip install platformio`. On other systems the VS Code extension normally manages its own Core installation. No upload or physical board is required for Wokwi. `pio device monitor` is for a physical serial port; use Wokwi's monitor for simulation.

## Architecture

- `Leg` controls coxa (horizontal rotation), femur (upper-leg lift), and tibia (lower leg). It maintains logical commanded positions, limits, targets, and 20 ms smooth interpolation.
- `Hexapod` owns `frontLeft`, `middleLeft`, `rearLeft`, `frontRight`, `middleRight`, and `rearRight` leg instances. `LegID` provides readable identifiers; `LegPose` is coxa/femur/tibia and `RobotPose` holds six leg poses in FL/ML/RL/FR/MR/RR order.
- Whole-robot poses share one start timestamp and duration. Every update advances all legs before publishing output, with no per-leg waits.
- `ServoOutput` stages 18 pulse widths and publishes them atomically. A hardware timer interrupt drives GPIO, latching the next complete set at each 20 ms frame boundary. Servo signals rise together and fall at their individual widths.
- `main.cpp` handles startup and bounded, nonblocking serial input. Startup centers and stands, then prints READY and waits for commands.

## Why V0.2 changes the PWM backend

ESP32-S3 has **8 LEDC channels**. The V0.1 ESP32Servo 3.2.1 source also supports MCPWM, but [Wokwi's peripheral table](https://docs.wokwi.com/guides/esp32) lists MCPWM as unsupported. Eighteen independent library outputs therefore cannot use V0.1's LEDC approach reliably in Wokwi. No PCA9685 simulation is introduced.

V0.2 uses Arduino core 2.x hardware timer 0 at 1 MHz, interrupting every **20 microseconds** to generate a 50 Hz GPIO waveform. All pins are distinct; no servo channels are shared. Pulse quantization is 20 us (about 1.8 degrees at the default mapping), with additional interrupt jitter possible. Most interrupts only advance the frame counter. This is a **simulation-oriented software PWM backend**, not a validated production motor controller. Simulator speed may be below real time.

The platform remains pinned to `espressif32@7.1.3`, `esp32-s3-devkitc-1`, Arduino 2.0.17, and UART0 at 115200. ESP32Servo is removed from build dependencies because the 18-output backend does not use it. Arduino 3 timer APIs differ; do not upgrade the framework without adapting and testing this backend.

## Leg IDs and GPIO map

| ID | Leg | Coxa | Femur | Tibia | Default inversion |
| --- | --- | --- | --- | --- | --- |
| FL | Front Left | 4 | 5 | 6 | false |
| ML | Middle Left | 7 | 8 | 9 | false |
| RL | Rear Left | 10 | 11 | 12 | false |
| FR | Front Right | 13 | 14 | 15 | true |
| MR | Middle Right | 16 | 17 | 18 | true |
| RR | Rear Right | 21 | 1 | 2 | true |

All GPIO/calibration values live in `RobotConfig.h`. The original FL pins 4/5/6 are retained. Pins avoid boot straps, USB 19/20, UART0 43/44, flash/PSRAM, and onboard LEDs. The diagram groups three servos per leg, left and right around the board, with FRONT/REAR labels. Servo IDs include both leg and joint. Click a blank area in the Wokwi circuit and press F to fit, or minus to zoom out if the large circuit is clipped.

## Calibration and mirrored joints

Each joint has a pin, minimum/maximum logical angle, neutral angle, offset, minimum/maximum pulse width, and inversion flag. Defaults are 65â€“115 degree logical limits, 90 degree neutral, zero offset, and 500â€“2500 us mapping endpoints. These endpoints describe the virtual 0â€“180 degree servo; they are not certified physical servo limits.

First clamp the logical command, then transform it:

`output = neutral + (inverted ? -1 : 1) * (logical - neutral) + offset`

Finally map output 0â€“180 degrees into the configured pulse endpoints. Thus opposite legs can receive identical logical lift commands while the right servos rotate oppositely. Right-side inversion defaults demonstrate mirroring only; calibrate every physical joint individually. Initialization validates finite values, the transformed range, pulse endpoints, allowed pins, and duplicate pins across all 18 joints before enabling PWM.

The same neutral-relative pose offsets apply to every leg. `standOffset`, `crouchOffset`, `upOffset`, and `downOffset` are configurable in `RobotConfig.h`. Stand defaults to neutral. These are angle tests; labels such as UP or CROUCH do not imply physically correct body motion.

## Serial commands

Use the **Wokwi serial terminal**, not a physical COM monitor. Type a command and press Enter; CR, LF, or CRLF is accepted. Commands and leg IDs are case-insensitive, and surrounding spaces are ignored. Lines over 47 characters are discarded; unknown commands/leg IDs produce an error. Input is serviced without long blocking waits.

| Command | Action |
| --- | --- |
| `walk` / `stop` | Continuous tripod motion / lower and stop |
| `help` | List commands |
| `stand` | All legs to configured standing pose |
| `center` | All joints to calibrated neutral |
| `crouch` | All legs to crouch angle test |
| `up` / `down` | Synchronized body up/down angle tests |
| `status` | Motion/diagnostic state and each leg's logical current/target angles |
| `test` | Test FL, ML, RL, FR, MR, RR in order |
| `test FL` | Test only FL; also accepts ML/RL/FR/MR/RR |

A diagnostic first centers all legs, then moves only the selected leg: lift â†’ forward â†’ backward â†’ neutral. It holds each pose briefly and stops when finished. A new motion/test command cancels the previous diagnostic; `help` and `status` leave motion running. Use `center` to cancel and return all legs to neutral. Typical single-leg diagnostics take about 9 simulated seconds, and the full sequence about 45 simulated seconds. Real elapsed time depends on Wokwi speed.

## Power and limitations

Virtual servos share the virtual ESP32 board's 5V/GND **only in simulation**. The physical robot must never power servos through the ESP32 board, regulator, or USB supply. Use a correctly sized independent servo rail at the selected servo's rated voltage, common ground, suitable wiring and protection. Plan two PCA9685 boards or another dedicated controller with at least 18 channels for the physical robot; replace `ServoOutput` at that stage.

No torque, current, collision, balance, backlash, load, or walking correctness is simulated. Joint positions are commanded estimates, not feedback. Initial physical angles are unknown, so first neutral activation can move abruptly. Real hardware requires unloaded individual calibration and physical safety validation. This version contains a servo-angle gait but no sensors, wireless control, robot geometry, or physically validated locomotion.

## Files

```text
include/Leg.h           Joint configuration and one-leg API
include/Pose.h          LegID, LegPose, RobotPose, tripod groups
include/RobotConfig.h   All 18 pin/calibration entries and test poses
include/Hexapod.h       Six-leg coordinator API
include/ServoOutput.h   Shared simulation PWM API
src/Leg.cpp            Calibration and retained smooth interpolation
src/Hexapod.cpp        Synchronized poses and nonblocking diagnostics
src/ServoOutput.cpp    Timer-driven 18-channel GPIO output
src/main.cpp           Startup and serial commands
platformio.ini         Existing ESP32-S3 build environment
wokwi.toml             Existing firmware/ELF paths
diagram.json           Six groups of three servos
test/validate_config.py Repeatable wiring/artifact checks
```

Build artifacts remain `.pio/build/esp32-s3-devkitc-1/firmware.bin` and `firmware.elf`. Both are required before launching Wokwi. `.venv`, `.pio`, and machine-specific VS Code settings remain ignored. No commits or pushes are performed by this update.

After building, run `.\.venv\Scripts\python.exe test/validate_config.py` to check the 18 unique permitted GPIO assignments, every servo's signal/power/ground connections, and the actual firmware/ELF paths. This structural test does not substitute for a simulator run.

## Future tripod groups and roadmap

Group A: **FL + MR + RL**. Group B: **FR + ML + RR**. These constants are defined in `Pose.h`; used by the tripod gait.

- V0.1 â€” one simulated 3-DOF leg â€” COMPLETE.
- V0.2 - six-leg architecture + 18-servo simulation - implemented.
- V0.3 - static poses + hold-W tripod angle gait - CURRENT.
- V0.4 - geometry-aware stance and gait refinement.
- V0.5 â€” inverse kinematics.
- V0.6 â€” IMU/body stabilization.
- V0.7 â€” sensors + wireless control.
- V1.0 â€” physical robot.
