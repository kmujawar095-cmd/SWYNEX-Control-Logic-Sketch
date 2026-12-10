# Control Logic – Automatic Water Tank Filling System

## 1. Purpose

Automatically fill a storage tank while preventing pump operation when the tank is full, source water is insufficient, STOP/emergency-stop is activated, or the maximum fill time is exceeded.

## 2. State machine

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> FILLING: START pressed and safety inputs healthy and tank not full
    IDLE --> FULL: Tank high-level switch indicates full
    FILLING --> FULL: High-level switch operates
    FILLING --> FAULT: Source water low / E-stop / max fill time
    FILLING --> IDLE: STOP opened
    FULL --> IDLE: Tank level falls below high limit
    IDLE --> FAULT: Source water low / E-stop
    FULL --> FAULT: Source water low / E-stop
    FAULT --> IDLE: Safety inputs healthy and fresh START press
```

STOP is given priority in the sketch and forces the pump output OFF and state to `IDLE`. Emergency-stop and source-water-low conditions force `FAULT`.

## 3. State and output table

| State | Pump output | Description |
|---|---|---|
| IDLE | OFF | Waiting for operator START |
| FILLING | ON | Filling while tank is below high-level limit |
| FULL | OFF | High-level switch has operated |
| FAULT | OFF | Unsafe condition or maximum fill time exceeded |

## 4. Inputs

| Signal | Type | Normal condition | Active/unsafe condition |
|---|---|---|---|
| START | NO pushbutton | Open / HIGH | Pressed / LOW |
| STOP | NC contact | Closed / LOW | Pressed or wire open / HIGH |
| TANK_NOT_FULL | NC float contact | Closed / LOW while below high limit | Opens / HIGH at high limit |
| SOURCE_WATER_OK | NC float contact | Closed / LOW while source water is adequate | Opens / HIGH when source is low |
| EMERGENCY_STOP | NC contact | Closed / LOW | Pressed or wire open / HIGH |

All switch inputs use Arduino `INPUT_PULLUP`, with contacts wired to GND. Confirm the selected float-switch contact arrangement against the actual sensor datasheet before wiring.

## 5. Outputs

| Signal | Type | Normal action |
|---|---|---|
| PUMP_RELAY | Digital output D8 | OFF except in FILLING |

The reference sketch assumes an active-HIGH relay input. Confirm relay polarity before connecting a load.

## 6. Operating sequence

1. On power-up, command the pump OFF and enter IDLE.
2. Continuously sample and debounce all inputs.
3. Give STOP, emergency-stop and source-water protection priority.
4. In IDLE, if tank is not full and a fresh START press occurs, enter FILLING.
5. In FILLING, keep the pump ON.
6. When the high-level switch operates, turn the pump OFF and enter FULL.
7. If source water becomes low, emergency stop opens, or maximum fill time expires, turn the pump OFF and enter FAULT.
8. In FULL, wait until the tank falls below the high-level threshold, then return to IDLE.
9. In FAULT, keep the pump OFF. After safety inputs are healthy, a fresh START press acknowledges the fault and returns to IDLE. A separate fresh START press is then required to begin filling.

## 7. Safety stops and protective behavior

- **STOP:** NC control contact opens; pump command is turned OFF.
- **Emergency stop:** NC contact opens; pump command is turned OFF and FAULT is entered. Use a separate hardwired safety path to interrupt the contactor coil.
- **Source water low:** NC contact opens; pump command is turned OFF and FAULT is entered to reduce dry-running risk.
- **Tank high-level limit:** NC contact opens at the high limit; pump command is turned OFF and FULL is entered.
- **Maximum fill time:** If filling exceeds 10 minutes, pump command is turned OFF and FAULT is entered. Adjust the limit to the tank and pump's validated fill time.
- **Power-up default:** Pump output is commanded OFF before normal operation.
- **Open-circuit behavior:** NC STOP, emergency-stop and source-water contacts are treated as unsafe if the circuit opens. The tank high-level contact opening stops filling.

## 8. Assumptions and limitations

- One pump fills one tank from a source with a separate source-water level switch.
- The controller is an educational prototype and is not a certified safety system.
- The sketch does not measure actual flow, detect a stuck relay, or provide independent redundant high-high level protection.
- A software-controlled Arduino output is not a substitute for a hardwired emergency stop, motor overload protection, correct contactor selection, earthing, isolation, or qualified electrical design.
- The NC contact wiring and float switch mechanics must be checked against the actual hardware. Test with the pump disconnected first.
