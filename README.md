# GPGPU Ising Model Simulation

High-performance 2D spin lattice simulation leveraging the Metropolis-Hastings algorithm, optimized for real-time visualization.

## Key Features

* **OpenCL-OpenGL Interop**: Shared contexts for zero-copy data transfer between compute and graphics pipelines.
* **GPGPU Acceleration**: Entire simulation logic resides on the GPU, using textures as state buffers to maximize throughput.
* **Checkerboard Update Pattern**: Optimized kernel execution to ensure data consistency and prevent race conditions during parallel spin updates.

## Custom UI Engine

The simulation is powered by a custom-built UI framework designed for low-latency interaction:
* **Bindless Textures**: Minimal driver overhead for texture management and instanced rendering.
* **Persistent Mapping**: Efficient CPU-GPU buffer synchronization for real-time UI state updates.
* **Event-driven Input**: High-frequency mouse/keyboard polling (300-600 FPS UI refresh rate).

  

https://github.com/user-attachments/assets/f22ed45f-933c-4767-ad3b-c25b1362d483

