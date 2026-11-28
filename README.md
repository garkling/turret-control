# Turret Control

A Windows desktop app that aims and fires a [**DJI RoboMaster S1**](https://www.dji.com/support/product/robomaster-s1) turret (a gimbal with a gel-bead blaster) with an ordinary mouse, and shows the turret live in a 3D scene.

![Overview: the turret, targets, a tracer and a hit](screenshots/overview.png)

## What it is for

The S1 is normally driven from DJI's app with on-screen sticks. This project drives the gimbal the way a shooter game does: mouse movement turns into a target angle, a motion profile takes the turret there smoothly within its speed and acceleration limits, and the mouse buttons arm and fire the blaster.

The main goal is precise, low-latency control that behaves the same on any mouse.   
The scene always draws the angle the turret reports, never the command that was sent, so delays and limits are visible as they are.

Until the hardware link is ready, a built-in simulator stands in for the turret.    
It has a drive with lag, limits, a fixed channel delay, a watchdog and a blaster.   
Switching to the real turret is in progress and is achieved by replacing the contract implementation only.

## Features

1. **Raw mouse input:** (Windows Raw Input) on its own thread: raw sensor count. All connected mice are summed.
2. **Positional control:** sensitivity is set in cm of mouse travel per 360° at the mouse DPI. A trapezoidal motion profile limits speed and acceleration and stops exactly on the target.
3. **Fire logic:** `Safe -> Armed -> Firing -> Cooldown`. The right button arms, the left fires, holding it fires automatically, the wheel sets a burst of 1–5. Releasing the right button makes the blaster safe.
4. **3D scene:** (Qt Quick 3D) + S1 model, a "ghost" showing where the turret is told to go, and a ring that marks the +-250° yaw stops.
5. **Targets:** up to 5 balls, dragged around the turret and lifted to any height; the turret can stand on a platform. A disc under each target shows whether a shot can reach it: green - the centre, yellow - only the edge at a pitch limit, red - not at all.
6. **Shots:** are traced from the reported angle with gravity drop.
7. **Cameras:** overview, behind the turret, top, and first person through a gun sight + a small barrel view.
8. **Real turret API**: in progress...

![First person through the gun sight](screenshots/first_person.png)

## Prerequisites

* Windows 10 or newer, x64
* Visual Studio 2022 or newer with the "Desktop development with C++" workload (MSVC, C++20)
* CMake 3.25+ and Ninja (both ship with Visual Studio)
* Qt 6.8 or newer, MSVC 64-bit build, with*Qt Quick 3D (developed on Qt 6.12)
* The environment variable `QT_DIR` pointing to the Qt kit, for example `C:\Qt\6.12.0\msvc2022_64`, and `%QT_DIR%\bin` in `PATH`

## Compilation

From a "x64 Native Tools Command Prompt for VS" (or after running `vcvars64.bat`):

```
cmake --preset msvc-release
cmake --build --preset msvc-release
```

For a debug build use `msvc-debug` in both commands. The build gives:

* `turret_app`: the application
* `turret_tests`: unit and contract tests
* `input_probe`: a console tester of mouse capture (devices, buttons, wheel, moves per second, dropped events)

### Running on another machine

`windeployqt` copies the Qt libraries and QML modules next to the executable:

```
windeployqt --release --qmldir app build\msvc-release\app\turret_app.exe
```

## Usage

```
build\msvc-release\app\turret_app.exe
```

The app starts connected to the simulator. The first start of a 3D build takes a few seconds while Qt compiles its shaders.

The log goes to the console and to `logs/turret.log` next to the executable. 
The console shows the main events, the file also gets a once-a-second summary of the control loop and the input.    
`--log-level trace|debug|info|warn|error` sets the file level (default `debug`).

### Recording
Started with `--record`, the app records the session to `sessions\<date>_<time>.jsonl` next to the executable: the mouse input, control on/off, settings, and every command and state on the link, one JSON object per line.   
- The 20 newest sessions are kept.    
- Without the flag nothing is recorded.   
- While recording, a red `REC` badge with the elapsed time sits at the top of the scene.

### Replaying

`--replay <file>` plays a recorded session back instead of reading the mice: the same moves, clicks, control on/off and settings at the same times, into a fresh simulator, so the scene shows the session again with its shots. 
- An orange `REPLAY` badge shows the position and length. 
- The camera can still be orbited and targets moved
- The cursor is not captured and nothing is recorded. 
- The target layout and the turret height aren't part of the recording.

### Controls

| Action                     | Control                                                                                      |
|----------------------------|----------------------------------------------------------------------------------------------|
| Take control of the turret | click in the scene                                                                           |
| Leave control              | `Esc`, or switch to another window                                                           |
| Aim                        | move the mouse: left/right is yaw, away/towards you is pitch                                 |
| Arm / fire                 | hold the right button / click the left; hold the left to keep firing                         |
| Burst size (1–5)           | mouse wheel while in control                                                                 |
| Orbit / zoom the camera    | drag in the scene / wheel, while not in control                                              |
| Move a target              | drag it, while not in control                                                                |
| Camera                     | `Overview`, `Behind`, `Top`, `Barrel` buttons, clicking the small barrel view opens `Barrel` |

### Side panel

* **Link:** transport and its status, input latency (mouse -> command) and link latency (command -> acknowledged).
* **Aim:** yaw and pitch, the turret angle -> the target angle.
* **Fire:** state, burst, shots fired, hits / traced shots (↺ resets).
* **Mouse:** cm per 360°, DPI, invert pitch.
* **Arena:** turret height, and for each target its bearing, distance, the pitch a shot needs (green / yellow / red as above) and its height. Targets are added and removed here.

The highest platform and the highest target are computed from the pitch limits so that, at the maximum, no target in the zone can be hit - for testing edge cases.

## How it works

```
input (Raw Input thread) --<events, SPSC queue>--> core (control loop, 100 Hz) ------Snapshot--> GUI (Qt Quick 3D)
                                                             | Command             ^ State
                                                             v                     |
                                                        ITurretLink: SimTurretLink | CanTurretLink
```

* **`libs/input`:** Raw Input on a message-only window, events with timestamps into a queue.
* **`libs/core`:** one control tick: events -> target angle -> motion profile -> fire logic -> command; a snapshot for the GUI. Pure C++, no Qt or Win32.
* **`libs/contract`:** the only interface shared with the hardware side: `ITurretLink`, `Command`, `State`, `Capabilities`.
* **`libs/transport`:** the simulator + the CAN transport in progress for the real link (`CanTurretLink`).
* **`libs/world`:** targets, shots with gravity, the aim solver and the reach limits.
* **`libs/session`:** the session file (JSON Lines): writer, reader and `RecordingLink`, a decorator that records any transport.
* **`libs/platform`:** the high-resolution timer.
* **`app`:** wiring, view models and QML.

## Testing

109 tests (GoogleTest):

```
ctest --preset msvc-debug
```

for the debug build, or 

```
ctest --test-dir build\msvc-release
```
for the release one.

Includes:
* Unit tests for each part.
* **Contract tests** (`tests/contract/`): one black-box suite for any `ITurretLink`: connects, acknowledges commands, reaches an angle, stays still when disabled, fires, stops on the watchdog, reconnects.

## Performance

Release build, 8 cores, window 1100 × 700:

|                       | idle           | firing 5 shots/s with tracers   |
|-----------------------|----------------|---------------------------------|
| frames per second     | ~1 (on change) | 60 (vsync)                      |
| render time per frame | 2.5 ms         | ~3 ms                           |
| CPU                   | 4% of one core | 47% of one core (6% of the CPU) |
| memory (working set)  | 196 MB         | 283 MB                          |


## Status

* Done: input, control, simulator, 3D scene, targets, shots, cameras.
* Next: session recording and replay, a file log, then the real turret over CAN with the simulator running alongside as a "shadow".

## Credits and license

The code is licensed under the GNU GPL v3, see [LICENSE](LICENSE).

> **The 3D model has its own license.** Everything in `app/assets/s1/` (meshes, textures and the QML files
> generated from them) is derived from "robomaster s1 finchtest" by finch.drone and is licensed under
> [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See [CREDITS.md](CREDITS.md).
