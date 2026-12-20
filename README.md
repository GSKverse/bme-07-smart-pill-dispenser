# Smart Medication Dispenser with Adherence Logging

**RTC-scheduled doses, servo carousel, persistent reminders, missed-dose detection and an EEPROM adherence log.**

[![Compile firmware](https://github.com/GSKverse/bme-07-smart-pill-dispenser/actions/workflows/compile.yml/badge.svg)](https://github.com/GSKverse/bme-07-smart-pill-dispenser/actions/workflows/compile.yml) ![Biomedical](https://img.shields.io/badge/Biomedical-project-b91c1c) ![Arduino](https://img.shields.io/badge/-Arduino-00979D) ![C++](https://img.shields.io/badge/-C%2B%2B-00599C) ![RTC](https://img.shields.io/badge/-RTC-6b7280) ![EEPROM](https://img.shields.io/badge/-EEPROM-1f2937) ![License: MIT](https://img.shields.io/badge/license-MIT-green)

![System architecture](docs/architecture.svg)

## Overview

Medication non-adherence is a major cause of avoidable hospital admissions. This dispenser follows a
daily schedule kept by a **DS3231 temperature-compensated RTC** (±2 ppm, battery-backed). At each dose
time it rotates a servo carousel to the next compartment and reminds the patient with sound and
light until the **TAKEN** button is pressed. Doses not confirmed within 30 minutes are recorded as
**missed**. A ring buffer of the last 16 events lives in EEPROM, giving caregivers an adherence
record that survives power loss.

### Key features

- DS3231 RTC with automatic time set on first boot
- 4 configurable daily dose times
- Servo carousel positions per dose
- Reminder until acknowledged; MISSED after 30 min
- 16-event EEPROM ring buffer with timestamps
- `LOG` command prints adherence history

## Signals

![Animated signal view](docs/signals.svg)

## How it works

**Each dose fires exactly once per day:** the scheduler stores the calendar day each dose last
fired, so a dose cannot repeat within its trigger minute or after a reset.

**Event log:** a 9-byte struct `{unixTime, dose, status}` is written to a 16-slot ring buffer
with a head pointer at address 0. `EEPROM.put()` and `update()` write only changed bytes, which
preserves the ~100k-cycle endurance.

```mermaid
sequenceDiagram
    participant RTC
    participant MCU as Arduino
    participant User
    participant EE as EEPROM
    RTC->>MCU: 13:00 matches dose 2
    MCU->>MCU: rotate carousel to slot 2
    loop until confirmed or 30 min
        MCU->>User: beep + flash
    end
    User->>MCU: press TAKEN
    MCU->>EE: log {time, dose 2, TAKEN}
```

## Hardware

### Bill of materials

| Qty | Component | Purpose |
|---|---|---|
| 1 | Arduino Uno | Controller |
| 1 | DS3231 RTC module + CR2032 | Timekeeping |
| 1 | SG90 servo + 4-slot carousel | Dispensing |
| 1 | 16×2 LCD with I²C | Display |
| 1 | Buzzer, LED, push button | Reminder / confirm |

### Wiring

![Wiring diagram](docs/wiring.svg)

<details><summary>Pin map</summary>

| Arduino pin | Module | Module pin |
|---|---|---|
| `5V` | DS3231 | VCC |
| `GND` | DS3231 | GND |
| `A4` | DS3231 | SDA |
| `A5` | DS3231 | SCL |
| `D9` | Servo | SIG |
| `5V` | Servo | V+ |
| `GND` | Servo | GND |
| `D2` | UI | TAKEN btn |
| `D5` | UI | LED |
| `D6` | UI | Buzzer |
| `5V` | LCD 16x2 I2C | VCC |
| `GND` | LCD 16x2 I2C | GND |
| `A4` | LCD 16x2 I2C | SDA |
| `A5` | LCD 16x2 I2C | SCL |

</details>

## Firmware


| Sketch | Target | Build size (avr-gcc -Os) |
|---|---|---|
| [`firmware/pill_dispenser/pill_dispenser.ino`](firmware/pill_dispenser/pill_dispenser.ino) | Arduino Uno (ATmega328P) | flash 16584 B (51%), RAM 651 B (32%) |

**Build**

```bash
arduino-cli core install arduino:avr
arduino-cli lib install "RTClib"
arduino-cli lib install "Servo"
arduino-cli lib install "LiquidCrystal I2C"
arduino-cli compile --fqbn arduino:avr:uno firmware/pill_dispenser
```

Every push is compiled automatically by GitHub Actions ([`compile.yml`](.github/workflows/compile.yml)).

### Serial output (115200 baud)

```text
> LOG
2026-12-20 8:00 dose 1 TAKEN
2026-12-20 13:31 dose 2 MISSED
```

## Verification plan

| Test | Method | Pass criterion |
|---|---|---|
| Scheduling | Set RTC to 07:59:50 | Dose 1 fires at 08:00:00 once |
| Missed dose | Ignore reminder 30 min | MISSED logged, alarm stops |
| Power loss | Unplug for 1 h | Clock and log intact |

## Safety & limitations

**Not a medical device.** This is an educational prototype. It has not been validated against clinical standards (e.g., IEC 60601, ISO 80601) and must not be used for diagnosis, monitoring or treatment decisions. A real dispenser needs tamper-resistance, a caregiver notification path and fail-safe behaviour on jams.

## Roadmap

- [ ] Wi-Fi (ESP32) caregiver notifications
- [ ] IR sensor to verify the pill was removed

## Repository layout

```text
.github/workflows/compile.yml
.gitignore
LICENSE
README.md
docs/architecture.svg
docs/signals.svg
docs/wiring.svg
firmware/pill_dispenser/pill_dispenser.ino
```

---

**BME-07 · Biomedical Electronics** — ⬅️ Previous: [Galvanic Skin Response Stress Monitor](https://github.com/GSKverse/bme-06-gsr-stress-monitor) · 🏠 [All projects](https://github.com/GSKverse) · Next: [IV Drip-Rate Monitor & Alarm](https://github.com/GSKverse/bme-08-iv-drip-rate-monitor) ➡️


<sub>© 2026 Gudipudi Sravan Kumar · MIT License</sub>
