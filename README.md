# Hexapod robot

[![Tests](https://github.com/Destroyer9239/hexaleg-robot-/actions/workflows/test.yml/badge.svg)](https://github.com/Destroyer9239/hexaleg-robot-/actions/workflows/test.yml)

Walking code for a six-legged robot with 18 servos, written in C++ for the ESP32-S3. **It runs in simulation only so far. There is no physical robot yet.**

Hold W and the legs move in a tripod gait: three legs hold the body up while the other three lift and swing forward, then they swap.

## What works

| Part | Status |
| --- | --- |
| Tripod gait, poses, per-joint limits and calibration | Written; passes automated tests |
| 18 servo signals from one ESP32-S3 | Written for the Wokwi simulator, not for real motors |
| Holding W in the Wokwi simulator | Not confirmed yet |
| Inverse kinematics, balance, sensors | Not started |
| Walking on a real robot | Not started |

The simulator shows 18 servo arms turning. It doesn't model weight, balance or feet touching the ground, so it can't show that the robot would really walk.

## Run the tests

These compile the real control code against a fake Arduino, so you don't need a board or a simulator:

```sh
python test/run_host_tests.py
```

You need Python and a C++ compiler (`c++`, `g++` or `clang++`). On Windows, run `pip install ziglang==0.16.0` instead of installing a compiler.

## Run the simulation

1. Open this folder in VS Code and install the recommended PlatformIO and Wokwi extensions.
2. Run **PlatformIO: Build**.
3. Press F1, choose **Wokwi: Start Simulator**, and wait for `READY`.
4. Click an empty part of the circuit and hold W. Release it to stop.

## More detail

- [Reference](docs/REFERENCE.md): architecture, pin map, calibration, serial commands and power safety
- [Handoff notes](HANDOFF.md): current state and what has been verified

**Never power real servos from the ESP32 board.** They need their own supply; see the reference.
