# HS-1

**HS-1 Kinematic Suit** is a full-body motion tracking system based on multiple ESP32-C3 nodes and BNO055 IMU sensors.

The project is designed to capture real-time body movement and orientation data, with support for sensor communication, data processing, and 3D visualization.

## Features

* Full-body motion tracking
* Multiple BNO055 IMU sensors
* ESP32-C3 sensor nodes
* I2C and UART communication
* Real-time motion data
* 3D model visualization
* Fusion 360 hardware design

## Technologies

* C++
* Python
* ESP32-C3
* BNO055
* I2C / UART
* PlatformIO
* Fusion 360



## Installation & Quick Start (Windows)

### Option 1: Download Pre-built Release (No Compiler Required)
1. Go to the [**Releases**](https://github.com/Perry1231/HS-1/releases) page on the right side of this repository.
2. Download the latest archive (`HS1_App_v1.1.0_Win64.zip`).
3. Extract the entire ZIP archive into any folder on your PC (make sure `HS1_App.exe` and the `Models/` folder stay in the same directory).
4. Run **`HS1_App.exe`**.

> **Note:** If Windows SmartScreen shows a warning for an unrecognized app, click **More info** $\rightarrow$ **Run anyway**.

---

### Option 2: Build from Source (CMake + MinGW/MSVC)
If you want to compile the visualizer yourself:

```bash
git clone [https://github.com/Perry1231/HS-1.git](https://github.com/Perry1231/HS-1.git)
cd HS-1/HS-1_Programm
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

The project is currently under development.


### This README is awailable only for short term , until update
