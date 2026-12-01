# 🎮 TILT-TRIS
### Tetris. Reimagined. Tilt-controlled. Built from the bare metal.

<p align="center">
  <strong>A custom embedded Tetris game powered by the ATmega328P, featuring a 32×8 LED matrix, motion-based controls, real-time audio, and concurrent state machines.</strong>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-ATmega328P-blue?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Language-Embedded%20C-orange?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Display-MAX7219-green?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Status-In%20Development-yellow?style=for-the-badge" />
</p>

---

<!--
PROJECT HERO IMAGE
Add your best photograph of the completed Tilt-Tris hardware inside the images/ folder.

Uncomment the following line when ready:

<p align="center">
  <img src="images/tilt-tris-hero.jpg" width="650" alt="Tilt-Tris hardware setup"/>
</p>
-->

## 🕹️ What is Tilt-Tris?

**Tilt-Tris** is a custom-built, motion-controlled implementation of the classic Tetris game, designed for an 8-column × 32-row LED matrix display.

Unlike conventional Tetris implementations, Tilt-Tris introduces physical interaction into gameplay. Move the falling pieces using a joystick or tilt the entire device using an MPU-6050 accelerometer and gyroscope.

The game features progressively increasing difficulty, dynamic soundtracks, real-time sound effects, persistent high scores, and a collection of additional gameplay mechanics.

And this isn't running on a high-level game engine.

The entire game is implemented using **low-level AVR C/C++, hardware peripherals, timer interrupts, and concurrent synchronous state machines.**

## ✨ Features

| Feature | Description |
|---|---|
| 🧱 32×8 LED Display | Custom Tetris gameplay on a MAX7219 LED matrix |
| 🎮 Joystick Controls | Move, rotate, and accelerate falling pieces |
| 📐 Motion Controls | MPU-6050-based tilt navigation |
| ⚡ Progressive Difficulty | Increasing gravity speed as levels advance |
| 🔊 Dynamic Audio | Background music, line-clear effects, and game-over sounds |
| 🏆 Persistent High Scores | Top three scores stored in EEPROM |
| ⏸️ Pause & Reset | Dedicated physical buttons |
| 🧠 Concurrent State Machines | Independent tasks scheduled using a timer-driven scheduler |
| 🎯 Advanced Gameplay | Planned wall kicks, T-spins, combo scoring, and cascade mode |

## 🎥 See It In Action

<!--
YOUTUBE DEMO 1: FULL GAMEPLAY
Replace VIDEO_ID with your actual YouTube video ID.

<p align="center">
  <a href="https://www.youtube.com/watch?v=VIDEO_ID">
    <img src="https://img.youtube.com/vi/VIDEO_ID/maxresdefault.jpg" width="650" alt="Tilt-Tris gameplay demo"/>
  </a>
</p>
-->

<!--
YOUTUBE DEMO 2: TILT CONTROLS

[Watch Tilt Controls Demo](https://youtu.be/VIDEO_ID)
-->

<!--
YOUTUBE DEMO 3: HARDWARE AND IMPLEMENTATION

[Watch Hardware Demonstration](https://youtu.be/VIDEO_ID)
-->

## 🛠️ Hardware Architecture

The project is built around the following hardware components:

| Component | Purpose |
|---|---|
| Elegoo UNO R3 (ATmega328P) | Main microcontroller |
| MAX7219 4-in-1 LED Matrix | 32×8 game display |
| MPU-6050 (GY-521) | Motion and tilt sensing |
| Analog Joystick | Manual gameplay controls |
| Passive Buzzer | Music and sound effects |
| Push Button 1 | Pause / Resume |
| Push Button 2 | Game Reset |
| ATmega328P EEPROM | Persistent high-score storage |

### Pin Configuration

The following table reflects the original project wiring plan. Update it if the final hardware rewiring changes any connections.

| Hardware | ATmega328P Pin |
|---|---|
| MAX7219 CS | D10 |
| MAX7219 DIN | D11 |
| MAX7219 CLK | D13 |
| MPU-6050 SDA | A4 |
| MPU-6050 SCL | A5 |
| Buzzer | D3 |
| Joystick VRx | A0 |
| Joystick VRy | A1 |
| Joystick SW | A2 |
| Pause Button | D2 |
| Reset Button | D4 |

All components share a common ground.

<!--
HARDWARE CONNECTION DIAGRAM

Add your wiring diagram to images/ and uncomment:

<p align="center">
  <img src="images/hardware-connections.png" width="700" alt="Tilt-Tris hardware connections"/>
</p>
-->

## 🎮 Gameplay & Controls

Tilt-Tris supports two different ways of interacting with the game.

### 1. Joystick Mode

| Joystick Input | Action |
|---|---|
| Left | Move piece left |
| Right | Move piece right |
| Up | Rotate piece clockwise |
| Down | Accelerate downward movement |

### 2. Motion Control Mode

The MPU-6050 provides physical tilt-based interaction.

| Physical Movement | Action |
|---|---|
| Tilt forward/backward | Horizontal piece movement |
| Tilt in one direction | Accelerated downward movement |
| Quick flick | Rotate the falling piece |

The motion-control implementation uses filtering, calibration offsets, thresholds, and hysteresis to make movement more controlled and reduce unwanted triggering.

### Additional Controls

- **Pause Button:** Pause or resume gameplay.
- **Reset Button:** Restart the game.

## 🧠 Software Architecture

One of the most important aspects of Tilt-Tris is its software architecture.

Instead of implementing the entire game inside a single blocking loop, the application uses a **timer-driven cooperative scheduler with concurrent synchronous state machines (SynchSMs).**

Each functionality is implemented as an independent task with its own state, execution period, and tick function.

### Concurrent Task Architecture

The current implementation defines 10 independent tasks:

| Task | Responsibility | Period |
|---|---|---:|
| ADC | Read joystick inputs | 50 ms |
| MPU | Process motion sensor data | 50 ms |
| Pause | Handle pause/resume | 50 ms |
| Reset | Handle game reset | 50 ms |
| Buzzer | Music and sound effects | 50 ms |
| Left/Right Shift | Horizontal movement | 100 ms |
| Drop | Accelerated downward movement | 100 ms |
| Rotate | Piece rotation | 100 ms |
| Gravity | Automatic piece movement | 50 ms |
| Display | Refresh LED matrix | 50 ms |

The scheduler calculates a Greatest Common Divisor (GCD) of task periods and uses a timer interrupt to determine when each task is ready to execute.

This allows multiple game functionalities to progress independently without relying on blocking delays.

### Game State Management

The game uses the following high-level states:

- `GS_START` – Start screen.
- `GS_PLAY` – Active gameplay.
- `GS_PAUSED` – Paused gameplay.
- `GS_LEVEL` – Level transition.
- `GS_OVER` – Game-over sequence.

Individual tasks also maintain their own state machines for input processing, display updates, gravity, audio, and other operations.

### Core Gameplay Logic

The game implements:

- Seven standard Tetris pieces.
- Randomized piece generation.
- Collision detection against the playing field.
- Piece locking and row clearing.
- Automatic downward movement.
- Increasing gravity speed with level progression.
- Scoring based on the number of rows cleared.
- Game-over detection.
- High-score ranking and EEPROM persistence.

## 🔊 Audio System

The buzzer is more than just an indicator.

Tilt-Tris incorporates a software-controlled audio system with:

- Background title music.
- Gameplay music.
- Level-transition music.
- Game-over music.
- Line-clear sound effects.
- Special four-line-clear sound effects.

The gameplay soundtrack also reacts to the height of the accumulated blocks.

As the stack approaches the top of the display, the music changes its tempo and pitch to increase the sense of urgency.

## 📸 Hardware Gallery

<!--
Add photographs to the images/ directory.

Suggested filenames:

images/tilt-tris-hero.jpg
images/hardware-front.jpg
images/hardware-back.jpg
images/led-matrix.jpg
images/joystick-setup.jpg
images/mpu6050-setup.jpg
images/circuit-connections.png

Example:

<p align="center">
  <img src="images/hardware-front.jpg" width="400" alt="Front view"/>
  <img src="images/hardware-back.jpg" width="400" alt="Back view"/>
</p>

<p align="center">
  <em>Tilt-Tris hardware assembly</em>
</p>
-->

## 🚀 Development Roadmap

Tilt-Tris is an evolving embedded systems project. The following features are part of the ongoing development and integration process.

- [x] Basic Tetris gameplay.
- [x] Seven standard Tetris pieces.
- [x] Collision detection and row clearing.
- [x] Joystick-based movement and rotation.
- [x] Automatic gravity and progressive difficulty.
- [x] Pause and reset functionality.
- [x] MPU-6050 tilt-based controls.
- [x] Buzzer music and gameplay sound effects.
- [x] EEPROM-based top-three high scores.
- [ ] Advanced rotation with wall kicks.
- [ ] T-spin detection and bonus scoring.
- [ ] Combo scoring.
- [ ] Cascade gameplay mode.
- [ ] Final hardware rewiring and integration.
- [ ] Complete gameplay testing and optimization.

## ⚙️ Development Environment

**Platform:** ATmega328P / Elegoo UNO R3

**Programming:** Embedded C/C++

**Development tools and libraries:**
- AVR-GCC toolchain.
- AVR Libc.
- Timer interrupt and scheduler support.
- MAX7219 display driver.
- ADC driver.
- MPU-6050 sensor driver.
- Custom Tetris and buzzer modules.

### Project Modules

The application is organized around separate hardware and gameplay modules, including:

| Module | Responsibility |
|---|---|
| `main.cpp` | Main application and task scheduler |
| `tetris.h` | Tetris gameplay and piece operations |
| `max7219.h` | LED matrix communication |
| `mpu6050.h` | Motion sensor interface |
| `adc.h` | Analog input conversion |
| `buzzer.h` | Audio generation |
| `timerISR.h` | Timer interrupt and scheduling |
| `helper.h` | Supporting utilities |

*The above represents the modules included by the current main application; additional implementation files and build configuration may be required.*

## 📂 Repository Structure

```text
Tilt-Tris/
│
├── images/
│   ├── tilt-tris-hero.jpg
│   ├── hardware-front.jpg
│   └── hardware-back.jpg
│
├── main.cpp
├── tetris.h
├── max7219.h
├── mpu6050.h
├── adc.h
├── buzzer.h
├── timerISR.h
├── helper.h
│
└── README.md
```

*Update this structure to match the final repository contents.*

## 🎯 Project Objective

Tilt-Tris explores the intersection of embedded programming, hardware interfacing, real-time scheduling, and interactive system design.

The objective is to build a complete game experience on a resource-constrained microcontroller while developing a deeper understanding of:

- AVR microcontroller architecture.
- Hardware peripherals and register-level programming.
- Timer interrupts and cooperative scheduling.
- Concurrent synchronous state machines.
- I2C communication and sensor integration.
- Analog-to-digital conversion.
- Non-volatile memory and EEPROM.
- Real-time input processing and output control.

---

## 👨‍💻 Author

**Sneh Ashish Shah**

M.S. Computer Engineering  
University of California, Riverside

[![GitHub](https://img.shields.io/badge/GitHub-snehshah--tech--2004-181717?style=flat&logo=github)](https://github.com/snehshah-tech-2004)

---

<p align="center">
  <strong>Built with logic. Played with motion. Powered by embedded systems.</strong>
</p>

<p align="center">
  ⭐ If you find this project interesting, consider giving the repository a star!
</p>