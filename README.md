# 4WD Ultrasonic Obstacle-Avoiding Car

![Platform](https://img.shields.io/badge/Platform-Arduino%20Uno-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![Language](https://img.shields.io/badge/Language-C%2B%2B%20(Arduino)-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Driver](https://img.shields.io/badge/Motor%20Driver-L293D%20Shield%20(74HC595)-4CAF50?style=for-the-badge)
![Dependencies](https://img.shields.io/badge/External%20Libraries-None-blue?style=for-the-badge)

An autonomous 4-wheel-drive (4WD) obstacle-avoiding robot built on **Arduino Uno**, an **L293D motor shield** (driven via direct 74HC595 shift-register control with zero external libraries), and **four HC-SR04 ultrasonic sensors** (Front, Left, Right, and Rear). Includes a dedicated hardware bring-up diagnostic suite for calibrating motors and verifying ultrasonic sensor wiring.

---

## System Overview & Finite State Machine

The main controller (`four_sensor_obstacle_car.ino`) runs a 4-state non-blocking finite state machine with sequential ultrasonic polling (30 ms inter-sensor spacing to minimize acoustic crosstalk) and smooth speed modulation:

```mermaid
stateDiagram-v2
    [*] --> MOVING
    MOVING --> REVERSING: Front/Left/Right <= 25 cm AND Rear > 25 cm
    MOVING --> TURNING: Front/Left/Right <= 25 cm AND Rear <= 25 cm
    REVERSING --> TURNING: Elapsed >= 350 ms OR Rear <= 25 cm
    TURNING --> MOVING: Elapsed >= 350 ms AND Front > 55 cm & Sides > 30 cm
    TURNING --> TURNING: Elapsed >= 1500 ms (flip turn direction, up to 3 attempts)
    TURNING --> STUCK: Turn attempts >= 3
    STUCK --> MOVING: Front > 55 cm AND Sides > 30 cm
```

### Key Navigation Parameters
- **Approach Slowdown:** Drops speed from `PWM 100` to `PWM 80` when any front-facing sensor reads `< 40 cm`, applying gentle differential steering (`-10 PWM`) away from single-side obstacles.
- **Hard Stop Threshold:** Triggers avoidance when Front, Left, or Right reads `<= 25 cm`.
- **Rear Safety Guard:** Checks the Rear HC-SR04 (`> 25 cm`) before reversing; immediately aborts reverse into `TURNING` if a rear obstacle appears.
- **Turn Direction Selection:** Compares Left vs. Right clearance (`> 10 cm` margin) and alternates directions if clearances are symmetric or if a turn times out (`1500 ms`).

---

## Hardware & Wiring

### Components
- Arduino Uno
- L293D 4-Channel Motor Shield (74HC595 shift register)
- 4× DC Geared Motors (4WD differential skid-steer chassis)
- 4× HC-SR04 Ultrasonic Distance Sensors
- External battery pack for motor power

### Ultrasonic Sensor Pinout

| Sensor | Position | `TRIG` Pin | `ECHO` Pin |
| :--- | :--- | :---: | :---: |
| Sensor 0 | **Front** | `A0` | `A1` |
| Sensor 1 | **Left** | `A2` | `A3` |
| Sensor 2 | **Right** | `A4` | `A5` |
| Sensor 3 | **Rear** | `D9` | `D10` |

### Motor Shield Mapping (L293D / 74HC595)

Shift-register control pins: `DIR_CLK = D4`, `DIR_EN = D7`, `DIR_SER = D8`, `DIR_LATCH = D12`.

| Channel | Physical Wheel | PWM Pin | 74HC595 Bits (`A` / `B`) | Software `INVERT` | Drive Group |
| :---: | :--- | :---: | :---: | :---: | :--- |
| **M1** | Front Right | `D11` | `2` / `3` | `false` | Right |
| **M2** | Front Left | `D3` | `1` / `4` | `false` | Left |
| **M3** | Rear Left | `D6` | `5` / `7` | `true` | Left |
| **M4** | Rear Right | `D5` | `0` / `6` | `true` | Right |

---

## Repository Structure

```text
4WD-Ultrasonic-Obstacle-Avoiding-Car/
├── firmware/
│   └── four_sensor_obstacle_car/
│       └── four_sensor_obstacle_car.ino   # Main 4-state autonomous navigation controller
├── diagnostics/
│   ├── motor_diagnostics/
│   │   └── motor_diagnostics.ino          # Sequential 4-motor spin & polarity verifier
│   └── sensor_diagnostics/
│       └── sensor_diagnostics.ino         # Interactive 4x HC-SR04 verifier & TRIG/ECHO swap detector
└── docs/
    └── media/                             # Placeholder for wiring diagrams, photos & demo clips
```

---

## Bring-Up & Usage

No third-party Arduino libraries are required.

1. **Verify Ultrasonic Sensors:**
   - Open `diagnostics/sensor_diagnostics/sensor_diagnostics.ino` in Arduino IDE and upload to the Uno.
   - Open Serial Monitor at **115200 baud** and hold your hand 10–20 cm in front of each sensor when prompted.
   - The sketch tests 20 samples per sensor, reports `PASS` / `UNSTABLE` / `NO RESPONSE`, and automatically checks whether `TRIG` and `ECHO` wires are swapped.
2. **Verify Motor Polarity & Wheel Mapping:**
   - Raise the chassis off the ground and upload `diagnostics/motor_diagnostics/motor_diagnostics.ino`.
   - Monitor at **9600 baud**; each motor (`M1`–`M4`) runs forward for 2 seconds with a 2-second pause so you can confirm all four wheels spin forward and match their mapped side.
3. **Run Autonomous Navigation:**
   - Upload `firmware/four_sensor_obstacle_car/four_sensor_obstacle_car.ino`.
   - Open Serial Monitor at **9600 baud** to view live distance telemetry and FSM state transitions (`MOVING`, `REVERSING`, `TURNING`, `STOPPED`) after the 5-second startup delay.

---

## Gallery & Media

> **[Placeholder — Visual Assets Pending]**  
> Add hardware photographs, wiring schematic, and obstacle-avoidance demo GIF/video to `docs/media/` and embed them here:
> - `docs/media/chassis-overview.jpg` — Full 4WD robot chassis photo
> - `docs/media/wiring-diagram.png` — Arduino Uno + L293D Shield + 4× HC-SR04 wiring diagram
> - `docs/media/demo.gif` — Autonomous obstacle-avoidance test run

---

## Author

**Shameer Hasan Riar** — Mechatronics Engineering Student, UET Taxila ([GitHub](https://github.com/shameer2k6-ctrl))
