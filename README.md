# Interactive City Traffic Simulation

A 2D city traffic simulation built in **C++ with OpenGL and FreeGLUT**. Six cars drive along a city street and respond to a traffic signal that you control from the keyboard. They stop at red, slow down at yellow and move at green, and the whole scene fades smoothly between day and night.

> Final project for **Computer Graphics (CSC3224)**, Section F, Fall 2026-27
> American International University-Bangladesh (AIUB), Faculty of Science and Technology
> Course Teacher: **Fahad Khandoker** · Group 08

| Day mode | Night mode |
| --- | --- |
| ![Day mode](images/screenshot_day.png) | ![Night mode](images/screenshot_night.png) |

---

## Table of Contents

- [Features](#features)
- [Controls](#controls)
- [How to Build and Run](#how-to-build-and-run)
- [Schematic Diagram](#schematic-diagram)
- [List of Objects](#list-of-objects)
- [Functions to Represent the Objects](#functions-to-represent-the-objects)
- [How the Cars Behave](#how-the-cars-behave)
- [Project Structure](#project-structure)
- [Team and Task Assignment](#team-and-task-assignment)
- [Future Improvements](#future-improvements)

---

## Features

- **City environment:** 8 buildings with lit windows, 4 trees, 3 streetlights, a road with lane dashes, a zebra crossing and a stop line.
- **Six animated cars:** each has rotating wheels, a shadow, head and rear lights, and headlight beams at night.
- **Manual traffic signal:** red, yellow and green lights. The active light is bright and the others are dim.
- **Realistic braking:** cars brake smoothly to stop before the line and keep a safe gap from the car ahead.
- **Day and night modes:**
  - Day mode has a glowing sun and moving clouds.
  - Night mode has a moon, 70 twinkling stars and glowing streetlights.
  - All colours fade smoothly between the two modes.
- **Dashboard:** shows the mode, the signal, the traffic state, the simulation speed and whether it is running or paused.
- **Controls:** pause, speed control from 0.25× to 4×, reset and a help screen.

## Controls

| Key | Action |
| --- | --- |
| `1` | Red light: cars stop |
| `2` | Yellow light: cars slow down |
| `3` | Green light: cars move |
| `SPACE` | Pause / resume |
| `D` | Day mode |
| `N` | Night mode |
| `+` / `-` | Increase / decrease simulation speed (0.25× to 4×) |
| `R` | Reset simulation |
| `H` | Show / hide help screen |
| `ESC` | Exit |

## How to Build and Run

### Requirements

- A C++ compiler (MinGW on Windows was used)
- OpenGL, GLU and **FreeGLUT**
- Code::Blocks 20.03 (optional, used during development)

### Code::Blocks (Windows)

1. Install FreeGLUT for MinGW. Copy the headers to `include/GL`, the `.a` libraries to `lib`, and `freeglut.dll` next to the program or to `System32`/`SysWOW64`.
2. Create a new empty C++ project and add `main.cpp`.
3. Open **Project → Build options → Linker settings** and add these libraries: `freeglut`, `opengl32`, `glu32`, `winmm`, `gdi32`.
4. Build and run with **F9**.

### Command line

**Windows (MinGW):**

```bash
g++ main.cpp -o TrafficSimulation.exe -lfreeglut -lopengl32 -lglu32
TrafficSimulation.exe
```

**Linux:**

```bash
sudo apt install freeglut3-dev
g++ main.cpp -o TrafficSimulation -lglut -lGLU -lGL
./TrafficSimulation
```

## Schematic Diagram

These diagrams plot every object on graph paper using the exact coordinates from `main.cpp`. The window is 1200 × 700, and `gluOrtho2D(0, 1200, 0, 700)` makes one unit equal one pixel, with (0, 0) at the bottom-left. One small square is 10 units. The signal is red and the six cars are queued at the stop line at x = 830.

**Day mode:** the sun with glow rings at (1030, 580) and three clouds.

![Day mode schematic diagram](images/diagram_day.png)

**Night mode:** the moon with craters at (1030, 580) and glowing street lamps.

![Night mode schematic diagram](images/diagram_night.png)

## List of Objects

| Object | Count | Position / size in code |
| --- | --- | --- |
| Sky | 1 | Gradient rectangle, y 290 to 700 |
| Sun / Moon | 1 | Centre (1030, 580); sun r 35 (+ glow 48, 65), moon r 31 |
| Stars | 70 | x = (i·173 + 35) mod 1200, y = 310 + (i·91 mod 350) |
| Clouds | 3 | 3 circles + rectangle; y = 590, 520, 625 |
| Buildings | 8 | Base y = 290; x from 10 to 1100; heights 150 to 240 |
| Trees | 4 | x = 100, 370, 670, 1080 |
| Streetlights | 3 | x = 235, 580, 1100 |
| Road and sidewalk | 1 | Road y 105 to 270; sidewalk y 270 to 291 |
| Lane dashes | 11 | 58 × 5, every 115 units at y = 185 |
| Zebra crossing | 7 stripes | x = 865 + 17i, 9 × 140 |
| Stop line | 1 | x = 830 |
| Traffic signal | 1 | Pole x = 800; box x 775 to 835, y 380 to 506 |
| Cars | 6 | 76 units long, drawn at y = 150 |
| Dashboard / control bar | 2 | Top y 645 to 700; bottom y 0 to 34 |

## Functions to Represent the Objects

| Function | Purpose |
| --- | --- |
| `drawRect`, `drawGradientRect` | Rectangles (`GL_QUADS`), sky gradient |
| `drawCircle`, `drawEllipse` | Circles and ellipses (`GL_TRIANGLE_FAN`) |
| `drawLine`, `drawText` | Lines (`GL_LINES`) and bitmap text |
| `mix(a, b, dayAmount)` | Blends night and day colours |
| `drawSky` | Sky, sun, moon and stars |
| `drawCloud` / `drawClouds` | Moving clouds |
| `drawBuilding` / `drawCityBuildings` | Buildings with roofs, windows and doors |
| `drawTree` / `drawTrees` | Trees |
| `drawStreetLight` / `drawStreetLights` | Streetlights with night glow |
| `drawRoad` | Sidewalk, road, dashes, zebra crossing, stop line |
| `drawWheel` / `drawCar` / `drawCars` | Cars with rotating wheels and headlight beams |
| `drawTrafficSignal` | Signal pole, box and three lights |
| `drawDashboard` / `drawControlBar` / `drawHelp` | Status bar, shortcut bar and help panel |

**FreeGLUT callbacks:**

- `keyboard()` handles the keys.
- `update()` runs every 16 ms (about 60 FPS) to move the cars and fade between day and night.
- `display()` redraws the scene.
- `reshape()` sets the 1200 × 700 projection.

## How the Cars Behave

`updateCars(dt)` picks a target speed for each car every frame. It then changes the car's speed toward that target by 220 px/s².

| Signal | Behaviour |
| --- | --- |
| **Red** | Cars brake with v = √(2 · a · d) so the front stops 10 px before the stop line. Cars already past the line keep going. |
| **Yellow** | Speed is capped at 35%. Cars brake only if they are within 110 px of the stop point. |
| **Green** | Cars accelerate to 125 px/s × the speed setting. |

When a car comes within 100 px of the car ahead, it slows down so the cars queue without touching. A car that leaves the right edge comes back in from the left. The wheels turn with `glRotatef` inside `glPushMatrix` / `glPopMatrix`.

## Project Structure

```
.
├── main.cpp          # Complete program (single file)
├── README.md
└── images/
    ├── screenshot_day.png
    ├── screenshot_night.png
    ├── diagram_day.png
    └── diagram_night.png
```

## Team and Task Assignment

| Member | ID | Responsibility | Main functions |
| --- | --- | --- | --- |
| **Murshed Ahmed** | 23-50910-1 | Simulation Engine and User Interface | `drawDashboard`, `drawControlBar`, `drawHelp`, `resetSimulation`, `display`, `update`, `keyboard`, `reshape`, `main` |
| **Argha Ghosh** | 23-50804-1 | City Environment | `drawSky`, `drawClouds`, `drawBuilding`, `drawTrees`, `drawStreetLights`, `drawRoad`, `drawCity` |
| **Ashfaq Khandaker** | 24-58723-2 | Vehicle Design and Animation | `drawWheel`, `drawCar`, `getNearestCarAhead`, `updateCars`, `drawCars` |
| **Esmail Akash** | 22-49166-3 | Traffic Signal System | `drawTrafficSignal`, `setTrafficSignal`, `getSignalName` |

## Future Improvements

- A second lane with traffic in the opposite direction
- Pedestrians crossing on the zebra crossing
- An automatic signal timer cycle
- Mouse control for the traffic signal

---

**Tools:** C++ · OpenGL · GLU · FreeGLUT · Code::Blocks 20.03 · MinGW · Windows
