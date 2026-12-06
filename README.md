# Black Hole

A real-time Schwarzschild black hole in C++ and OpenGL. Every pixel traces a light ray that bends through curved space, using the equations of general relativity.

![black hole](<img width="1208" height="880" alt="Screenshot From 2026-12-05 22-47-18" src="https://github.com/user-attachments/assets/a8d233a6-feeb-4635-a65b-9e6e29b9fe54" />
)

## What you see

- **Lensed sky.** Stars and gas bend around the hole, and you can see the Einstein ring.
- **Shadow and photon ring.** The black circle is where light can't escape.
- **Accretion disk.** The inner edge sits at the innermost stable orbit (r = 6). The disk is lensed, so you see its far side bent over the top and under the bottom of the hole.
- **Doppler beaming.** The side of the disk moving toward you is brighter.
- **Gravitational redshift.** Light from deep in the well is dimmer and redder.
- **A throwable rock.** It follows the same GR physics as the camera: it can orbit, slingshot, or get swallowed.
- **A live camera.** You are in orbit around the hole, under the same physics.


## How it works

- **One ray per pixel.** The shader starts a ray at the camera and steps it forward in small steps. At each step gravity bends it toward the hole.
- **Where the ray ends decides the pixel.**
  - It crosses the disk plane: the pixel gets disk colour.
  - It falls inside r = 2: the pixel is black.
  - It escapes: the pixel shows the bent sky.
- **Disk brightness** is scaled by one factor `g` per spot. It combines the Doppler effect from the disk's orbital motion with the redshift from climbing out of gravity.
- **The camera and the rock** are moved by the same GR orbit code in `physics.cpp`.


## Controls

Click the icons and drag the sliders, or use the keys.

| On screen | Key | What it does |
| **THROW** | Space | Fires the rock toward the hole |
| **BRAKE** | W | Slows your orbit by 5% |
| **THRUST** | S | Speeds up your orbit by 5% |
| **CLOSE** | C | Moves the camera to r = 8, close to the hole |
| **SPEED** slider || How fast the rock is thrown (0.05 to 0.9 of the speed of light) |
| **IMPACT** slider || How far off-centre the rock is aimed (0 to 30). 0 is straight at the hole |

The window title shows the current impact `b`, speed `v` and camera radius `r`. The terminal prints whether the rock was **SWALLOWED** or **escaped**. If the camera falls in or flies away, it resets.

## Build and run

Needs `g++`, GLFW and GLEW. On Fedora:

```bash
sudo dnf install gcc-c++ glfw-devel glew-devel
./build.sh
```

## Files

- `src/disk.cpp`: the window, controls, and the shader that traces every ray
- `src/physics.cpp`, `src/physics.h`: the orbit simulation (GR gravity and the integrator)
- `build.sh`: builds and runs

Units: G = c = M = 1, so the event horizon is at r = 2.
