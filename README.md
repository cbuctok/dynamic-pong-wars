# Dynamic Pong Wars - CUDA Version

GPU-accelerated version of [Dynamic Pong Wars](https://github.com/markodenic/dynamic-pong-wars) using NVIDIA CUDA for parallel physics simulation.

This implementation leverages CUDA kernels to parallelize ball physics, collision detection, and grid updates for high-performance real-time simulation.

---

## Features

### CUDA Acceleration
- **Parallel Ball Physics**: Each ball's physics updated in parallel using CUDA threads
- **Parallel Collision Detection**: GPU-accelerated collision detection across all grid tiles
- **Parallel Score Computation**: Fast score calculation using parallel reduction
- **GPU Random Number Generation**: Hardware-accelerated randomness using cuRAND

### Controls
- **SPACE**: Play/Pause simulation
- **R**: Reset to initial state
- **Q/ESC**: Quit application

---

## Requirements

- **NVIDIA GPU** with CUDA support (Compute Capability 6.0+)
- **CUDA Toolkit** (version 10.0 or higher)
- **OpenGL Development Libraries**
- **GLFW3** (window management)
- **GLEW** (OpenGL extension wrangler)

### Ubuntu/Debian Installation
```bash
sudo apt-get update
sudo apt-get install nvidia-cuda-toolkit
sudo apt-get install libglfw3-dev libglew-dev
sudo apt-get install build-essential
```

### Fedora/RHEL Installation
```bash
sudo dnf install cuda
sudo dnf install glfw-devel glew-devel
sudo dnf install gcc-c++
```

---

## Building

Simply run:
```bash
make
```

This will compile both the CUDA kernels and C++ host code, linking them together into the executable `pong_wars`.

---

## Running

Execute the compiled binary:
```bash
./pong_wars
```

Or use the make target:
```bash
make run
```

---

## Architecture

### Files
- **main.cpp**: OpenGL rendering and event handling
- **pong_wars.cu**: CUDA kernels for physics simulation
- **pong_wars.cuh**: Header file with shared definitions
- **Makefile**: Build configuration
- **index.html**: Original JavaScript version (browser-based)

### CUDA Kernels

1. **updateBallsKernel**: Updates ball velocities with random acceleration and clamps speed
2. **detectCollisionsKernel**: Detects ball-tile collisions and updates territory ownership
3. **computeScoresKernel**: Parallel reduction to count tiles owned by each team
4. **initRandomStates**: Initializes cuRAND states for randomness

### Performance

The CUDA version processes all physics and collision detection on the GPU, allowing for:
- Scalability to many more balls (currently 2, easily expandable)
- Higher grid resolutions
- Real-time performance even with complex physics

---

## Cleaning

Remove compiled objects and executable:
```bash
make clean
```

---

## Original Credit

Original JavaScript version built by [Marko Denic](https://markodenic.tech)
Inspired by [Koen van Gilst](https://github.com/vnglst) and his original [Pong Wars](https://github.com/vnglst/pong-wars).

CUDA implementation provides GPU acceleration for enhanced performance.
