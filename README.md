Ось детальний, професійно оформлений **`README.md`** для головного опису репозиторію на GitHub. Він написаний англійською (стандарт для open-source проєктів), охоплює всю архітектуру проєкту, функціонал інтерфейсу, апаратну частину, інструкцію зі збірки та запуску портативної версії.

Ти можеш просто скопіювати цей текст і вставити його у свій файл **`README.md`** у корені репозиторію.

---

```markdown
# HS-1 Exoskeleton — Full-Body Kinematic Configurator & Telemetry Visualizer

**HS-1 Visualizer** is a high-performance, standalone C++ desktop application built with **Raylib** for real-time 3D kinematic visualization, sensor calibration, motion recording, and telemetry diagnostics of the **13-node HS-1 full-body motion-tracking suit**.

Designed for low-latency hardware-in-the-loop workflows, the application connects over UART to an **ESP32-C3 SuperMini + BNO055 9-DOF IMU** sensor network, propagates hierarchical limb rotations in real time, and compiles into a zero-dependency portable Windows executable.

---

## Key Features

### 1. Real-Time 3D Hierarchical Kinematics
* **13-Segment Articulated Skeleton:** Models the complete human kinematic chain (*Body/Torso root, Right/Left Biceps, Forearms, Hands, Upper Legs, Lower Legs, and Feet*) using custom binary `.stl` anatomical meshes.
* **Parent-Child Rotation Propagation:** Dynamic IMU orientation updates (`Pitch`, `Yaw`, `Roll`) propagate naturally down each limb hierarchy while preserving static STL mounting offsets.
* **Interactive 3D Raycast Selection:** Click any 3D segment to inspect its parent joint, local offset, mounting rotation, and live sensor angles (click again to deselect). Features hover highlighting (`GOLD`), active selection wireframes (`LIME`), and toggleable skeleton bone overlays.
* **Live Part Calibration (`Part Controls`):** Fine-tune local joint offsets (`X/Y/Z`), mounting rotations, and mesh scale directly in the 3D viewport and persist changes to `exoskeleton_config.txt`.

### 2. Joint Activity Monitor & Live 3-Axis Oscilloscope
* **Interactive Joint Selector:** Click any of the 13 body segments in the live status table (or pre-select a part in 3D) to inspect its real-time waveform.
* **3-Axis Real-Time Graph:** Plots **Pitch (X)**, **Yaw (Y)**, and **Roll (Z)** curves across a rolling 240-frame history buffer with `-180°` to `+180°` reference grid lines, live numerical degree readouts, and a one-click **Clear Graph** reset.
* **Excursion & Activity Tracking:** Tracks real-time movement detection (`Idle` vs. `Moving`), telemetry refresh rate (`Hz`), and Min/Max Pitch excursion peaks per joint.

### 3. Motion Recorder & CSV Trajectory Pipeline
* **Capture & Replay (`REC` / `STOP` / `PLAY`):** Record full-body 13-joint motion sequences with accurate timestamps and replay them on the 3D skeleton at **`0.5x`**, **`1.0x`**, or **`2.0x`** speed.
* **Native Windows File Integration:** Export captured trajectories to structured `.csv` files (`Frame`, `Timestamp_s`, and `Pitch/Yaw/Roll` for all 13 parts) or load external recordings via a native Windows file picker (`Select CSV File from PC...`).

### 4. Suit Connection & Node Scanner (`Connect`)
* **Serial Hub Management:** Configure `COM1–COM10` ports and baud rates (`115200` to `921600` baud).
* **Hardware Commands & Diagnostics:** Send `CMD:SCAN` to detect active suit nodes, `CMD:TARE` to zero/calibrate all 13 IMU sensors simultaneously, and monitor live `ONLINE / OFFLINE` status across the 13-node matrix.

### 5. 2D Body Map & Customizable Environment
* **2D Connection Overview:** Fullscreen schematic diagram displaying real-time connection status (`Green = Connected`, `White = Disconnected`) for every suit block.
* **Configurable Workspace:** Customize window resolution (`1280x720` up to `1920x1080` borderless), target FPS (`30 / 60 / 120 / Unlimited`), camera FOV & speed, 3D scene themes (*Dark Gray, Pure Black OLED, Blueprint CAD, Light Studio*), motion smoothing filters, and custom keyboard bindings—all saved to `program_settings.txt`.
* **Built-in Help Overlay (`F1`):** Quick-reference modal covering camera controls, hotkeys, and system workflow.

---

## Project Architecture

The codebase is organized into modular, single-responsibility C++ components:

```text
HS-1_Programm/
├── CMakeLists.txt               # CMake build configuration (FetchContent Raylib 5.0 + static linking)
├── app/                         # Application logic, UI screens, and 3D viewport
│   ├── app_state.h              # Centralized state struct (transforms, telemetry history, settings)
│   ├── main.cpp                 # Entry point, main loop, telemetry rate & playback updates
│   ├── skeleton_kinematics.h/.cpp # Hierarchical forward kinematics, STL loading, config I/O
│   ├── viewport_3d.h/.cpp       # 3D scene rendering, raycast picking, Part Controls & Help modal
│   ├── ui_screens.h/.cpp        # Joint Activity graph, Connect, Settings, Recorder & 2D Map views
│   └── file_utils.h/.cpp        # Native Windows OpenFileDialog & CSV parser/exporter
├── core/                        # Low-level hardware & asset utilities
│   ├── stl_loader.h             # Binary STL mesh parser for Raylib
│   ├── serial_reader.h/.cpp     # Windows WinAPI COM port serial communication
│   └── json.hpp                 # nlohmann/json telemetry parser
├── Models/                      # 13 anatomical STL exoskeleton meshes
├── tools/                       # Developer utilities (STL conversion & mesh fixing scripts)
├── exoskeleton_config.txt       # Saved joint offsets, mounting rotations & scale
└── program_settings.txt         # Saved display, UART, camera & keybind preferences

```

---

## Hardware Stack (HS-1 Suit)

* **Microcontrollers:** ESP32-C3 SuperMini nodes
* **Inertial Sensors:** BNO055 9-DOF Absolute Orientation IMUs (I2C / UART)
* **Telemetry Link:** High-speed UART Serial (`115200 – 921600 baud`) streaming 13-joint Euler orientation packets

---

## Building from Source (Windows / MinGW)

### Prerequisites

* **CMake** (3.14 or higher)
* **MinGW-w64 (GCC)** with C++17 support (e.g., via MSYS2 `ucrt64`)
* Internet connection on first configure (CMake automatically fetches **Raylib 5.0** and **nlohmann/json** via `FetchContent`)

### Compile Commands

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

```

After compilation, CMake automatically copies the `Models/` directory next to `build/HS1_App.exe`.

---

## Creating a Portable Release Package

Because `HS1_App.exe` is statically linked (`-static -static-libgcc -static-libstdc++` with static Raylib), it runs on any Windows 10/11 machine without requiring MinGW or external DLLs.

To bundle a standalone `.zip` distribution:

```powershell
New-Item -ItemType Directory -Force -Path "release_pkg"
Copy-Item "build\HS1_App.exe" -Destination "release_pkg\"
Copy-Item "Models" -Destination "release_pkg\Models" -Recurse
Copy-Item "exoskeleton_config.txt" -Destination "release_pkg\"
Compress-Archive -Path "release_pkg\*" -DestinationPath "HS1_App_Win64.zip" -Force
Remove-Item "release_pkg" -Recurse -Force

```

---

## Controls & Shortcuts

| Input | Action |
| --- | --- |
| **Left Mouse Button (LMB)** | Select / deselect 3D exoskeleton segment or interact with UI |
| **Hold Right Mouse Button (RMB) + Mouse** | Orbit 3D camera freely |
| **Arrow Keys** *(customizable)* | Move camera Forward / Backward / Left / Right |
| **Left Shift / Left Ctrl** *(customizable)* | Elevate camera Up / Down |
| **`R`** | Reset 3D camera to default front view |
| **`+` / `-**` | Scale currently selected 3D segment |
| **`F1`** | Toggle built-in User Guide modal |
| **`ESC`** | Close modal or toggle cursor lock |

```
