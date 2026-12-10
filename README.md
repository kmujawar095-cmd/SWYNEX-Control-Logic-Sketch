# SWYNEX – Automatic Water Tank Filling System

**Internship task:** Task 2 – Control Logic Sketch  
**Project type:** Control logic / finite-state machine  
**Reference implementation:** Arduino Uno, Embedded C++

## Project summary

This project describes an automatic water tank filling controller. A pump is allowed to run only when the operator requests filling, the tank has not reached its high-level limit, source water is available, and the stop/emergency-stop circuits are healthy.

The controller uses a finite-state machine with four states:

- `IDLE` – pump is OFF and the controller waits for a start request.
- `FILLING` – pump is ON while the tank is below its high-level limit.
- `FULL` – pump is OFF because the high-level switch has operated.
- `FAULT` – pump is OFF after an emergency-stop, source-water-low, or maximum-fill-time condition. A fresh START press acknowledges the fault after the safety inputs return healthy.

## Files in this repository

| File | Purpose |
|---|---|
| `Automatic_Water_Tank_Control.ino` | Arduino reference implementation |
| `CONTROL_LOGIC.md` | State diagram, state table, I/O list, safety and operating sequence |
| `README.md` | Project overview and run instructions |
| `LINKEDIN_POST.md` | Suggested public project post |

## Inputs

The sketch uses `INPUT_PULLUP`. Switch contacts are wired between the Arduino input and GND.

| Input | Pin | Contact / meaning |
|---|---:|---|
| START | D2 | NO pushbutton; pressed = LOW |
| STOP | D3 | NC contact; healthy = LOW, pressed/open = HIGH |
| TANK_NOT_FULL | D4 | NC float contact; closed while below high limit, opens at high limit |
| SOURCE_WATER_OK | D5 | NC float contact; closed while source water is adequate, opens on low source level |
| EMERGENCY_STOP | D6 | NC contact; healthy = LOW, pressed/open = HIGH |

An open circuit on the NC stop, source-water, or emergency-stop input is treated as an unsafe condition. The tank high-level contact opening stops filling, which is the safe direction for that input.

## Outputs

| Output | Pin | Action |
|---|---:|---|
| Pump relay command | D8 | ON only in `FILLING`; OFF in all other states |

The example assumes an active-HIGH relay input. Check the relay module documentation and verify output polarity with the pump disconnected before use.

## Timing and safety settings

- Input debounce: 40 ms.
- Maximum continuous fill time: 10 minutes (configurable).
- No `delay()` is used; timing is checked using `millis()`.

## Run the sketch

1. Install Arduino IDE.
2. Open `Automatic_Water_Tank_Control.ino`.
3. Select Arduino Uno (or adapt pin assignments for your board).
4. Compile and upload with the pump disconnected.
5. Open Serial Monitor at 9600 baud to observe state messages.
6. Test each input using safe low-voltage switches before connecting any pump-control hardware.

## Important hardware safety note

This is an educational control-logic reference, not a certified safety controller or a complete mains wiring design. Do not connect a pump or mains voltage directly to an Arduino pin. Use a correctly rated relay/contactor, overload and short-circuit protection, suitable isolation, enclosure and wiring. The emergency stop should interrupt the contactor coil through an appropriately rated hardwired circuit, independent of the Arduino. Have the electrical installation reviewed by a qualified person. Never run a pump dry or leave an untested prototype unattended.

## Verification checklist

- [ ] Pump output remains OFF after power-up.
- [ ] START enters `FILLING` only when all safety inputs are healthy and tank is not full.
- [ ] High-level switch stops the pump and enters `FULL`.
- [ ] STOP opens the control circuit and stops the pump.
- [ ] Emergency stop opens the control circuit and enters `FAULT`.
- [ ] Source-water-low condition stops the pump and enters `FAULT`.
- [ ] Maximum fill time causes a latched `FAULT`.
- [ ] A fresh START press acknowledges a fault after safety conditions are restored.
- [ ] Physical tests completed with pump disconnected before any load testing.

## Author

Replace this line with your name.
