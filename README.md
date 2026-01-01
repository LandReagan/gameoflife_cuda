# CUDA Game of Life

A high-performance implementation of Conway's Game of Life using **CUDA** for parallel computation and **SFML/ImGui** for real-time visualization.

This project demonstrates how to bridge the gap between GPU computing and interactive graphics using **Modern CMake** practices. It is designed to be portable across **Linux** distributions and **Windows (via WSL 2)** without version conflicts, as it manages high-level dependencies automatically.

## 🚀 Features

* **CUDA Accelerated:** Simulation logic runs entirely on the GPU (Kernel-based parallel processing).
* **Interactive UI:** Real-time controls using **Dear ImGui** (Pause, Reset, Speed control, Toroidal toggle).
* **High Performance:** Capable of simulating and rendering large grids at 60+ FPS.
* **Modern Build System:** Uses CMake `FetchContent` to download and compile SFML and ImGui from source, ensuring strict compatibility.

## 🛠 Installation & Build Guide

### 1. Prerequisites

* **Hardware:** NVIDIA GPU with CUDA support.
* **OS:** Linux (Ubuntu 20.04+, Fedora, etc.) OR Windows 10/11 with **WSL 2**.
* **Drivers:** Latest NVIDIA Drivers installed on the host system.

### 2. System Dependencies

While CMake handles the C++ libraries (SFML, ImGui), you must install the **CUDA Toolkit** and the **low-level system development headers** required to build graphical applications.

**For Ubuntu / Debian / WSL:**

```bash
# 1. Update packages
sudo apt update

# 2. Install Build Tools & CMake
sudo apt install build-essential cmake git

# 3. Install CUDA Toolkit
# Ensure 'nvcc' is in your PATH.
sudo apt install nvidia-cuda-toolkit

# 4. Install SFML Build Dependencies
# These are required to compile SFML from source (X11, OpenGL, UDev, etc.)
sudo apt install \
    libudev-dev \
    libxrandr-dev \
    libxcursor-dev \
    libxi-dev \
    libfreetype-dev \
    libgl1-mesa-dev \
    libx11-dev
```

### 3. Build the Project

```bash
# 1. Clone the repository
git clone <your-repo-url>
cd GameOfLife_CUDA

# 2. Create build directory
mkdir build
cd build

# 3. Configure with CMake
# This step will download SFML and ImGui automatically (~100MB).
# It will also detect your GPU architecture automatically.
cmake ..

# 4. Compile
# Use -j to compile in parallel (faster)
make -j$(nproc)
```

### 4. Run

```bash
./GameOfLife
```

---

## ⚙️ Configuration & Architecture

### GPU Architecture
By default, the project is configured to detect the architecture of the GPU installed on the build machine (`native`).

If you need to build for a specific architecture (e.g., for distribution or CI/CD), you can override this variable:

```bash
# Example for RTX 3000 series (Ampere / sm_86)
cmake -DCMAKE_CUDA_ARCHITECTURES=86 ..
```

### VS Code IntelliSense
The project generates a `compile_commands.json` file in the build directory. To fix IntelliSense errors in VS Code:
1.  Run the CMake configuration step.
2.  Open VS Code Command Palette (`Ctrl+Shift+P`).
3.  Search for `C/C++: Edit Configurations (UI)`.
4.  Set **Compile commands** to: `${workspaceFolder}/build/compile_commands.json`.

## 🔧 Troubleshooting

**Error: `Could not find UDev library`**
> You are missing the system dependencies. Run step 2 of the installation guide (`sudo apt install libudev-dev ...`), then delete the `build` folder and try again.

**WSL Users: Multi-monitor issues**
> If the window opens on a secondary screen and causes flickering or black screens, this is a known WSLg behavior. Try moving the window to the primary display or updating WSL (`wsl --update`).