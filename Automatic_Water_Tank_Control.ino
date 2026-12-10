/*
  SWYNEX - Automatic Water Tank Filling System
  Control Logic Sketch | Internship Task 2

  Board: Arduino Uno (pin assignments can be changed)
  Pump: relay module controlling a suitably rated pump contactor

  INPUT WIRING (all switch inputs use INPUT_PULLUP):
  - START button: normally-open (NO), between D2 and GND.
  - STOP contact: normally-closed (NC), between D3 and GND.
  - TANK_NOT_FULL float switch: NC contact closed while tank is below
    the high-level limit; opens at the high-level limit. D4 to GND.
  - SOURCE_WATER_OK float switch: NC contact closed while source water
    is adequate; opens when source water is too low. D5 to GND.
  - EMERGENCY_STOP: NC contact closed when healthy; opens when pressed.
    D6 to GND.

  OUTPUT:
  - Pump relay control on D8. This sketch assumes ACTIVE-HIGH relay logic.
    Verify your relay module's polarity before connecting a real pump.

  SAFETY:
  - Pump is commanded OFF at startup and in every state except FILLING.
  - Stop, emergency stop, source-low condition and maximum run time stop
    pump operation.
  - The emergency-stop circuit should also interrupt the pump contactor
    coil through an appropriately rated hardwired safety circuit. Software
    is not a substitute for a physical emergency stop or electrical
    protection.
*/

const byte START_PIN          = 2;
const byte STOP_NC_PIN        = 3;
const byte TANK_NOT_FULL_PIN  = 4;
const byte SOURCE_WATER_OK_PIN= 5;
const byte E_STOP_NC_PIN      = 6;
const byte PUMP_RELAY_PIN     = 8;

const bool RELAY_ON  = HIGH;
const bool RELAY_OFF = LOW;

const unsigned long DEBOUNCE_MS = 40UL;
const unsigned long MAX_FILL_TIME_MS = 10UL * 60UL * 1000UL; // 10 minutes

enum SystemState {
  IDLE,
  FILLING,
  FULL,
  FAULT
};

SystemState state = IDLE;
unsigned long fillStartedAt = 0;

struct DebouncedInput {
  byte pin;
  bool stableState;
  bool lastRawState;
  unsigned long lastChangeAt;
};

DebouncedInput startInput;
DebouncedInput stopInput;
DebouncedInput tankInput;
DebouncedInput sourceInput;
DebouncedInput eStopInput;

void beginInput(DebouncedInput &input, byte pin) {
  input.pin = pin;
  pinMode(pin, INPUT_PULLUP);
  bool raw = digitalRead(pin);
  input.stableState = raw;
  input.lastRawState = raw;
  input.lastChangeAt = millis();
}

void updateInput(DebouncedInput &input, unsigned long now) {
  bool raw = digitalRead(input.pin);

  if (raw != input.lastRawState) {
    input.lastRawState = raw;
    input.lastChangeAt = now;
  }

  if ((now - input.lastChangeAt) >= DEBOUNCE_MS) {
    input.stableState = input.lastRawState;
  }
}

// INPUT_PULLUP wiring: a closed contact to GND reads LOW.
bool isActiveLow(const DebouncedInput &input) {
  return input.stableState == LOW;
}

void setPump(bool on) {
  digitalWrite(PUMP_RELAY_PIN, on ? RELAY_ON : RELAY_OFF);
}

void enterState(SystemState newState) {
  state = newState;

  // Default-safe output: pump OFF unless FILLING.
  setPump(state == FILLING);

  if (state == FILLING) {
    fillStartedAt = millis();
    Serial.println(F("STATE: FILLING"));
  } else if (state == IDLE) {
    Serial.println(F("STATE: IDLE"));
  } else if (state == FULL) {
    Serial.println(F("STATE: FULL - target level reached"));
  } else if (state == FAULT) {
    Serial.println(F("STATE: FAULT - pump stopped; inspect and reset"));
  }
}

void setup() {
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  setPump(false); // Set output OFF before starting the state machine.

  Serial.begin(9600);

  beginInput(startInput, START_PIN);
  beginInput(stopInput, STOP_NC_PIN);
  beginInput(tankInput, TANK_NOT_FULL_PIN);
  beginInput(sourceInput, SOURCE_WATER_OK_PIN);
  beginInput(eStopInput, E_STOP_NC_PIN);

  enterState(IDLE);
  Serial.println(F("SWYNEX Automatic Water Tank Controller ready."));
}

void loop() {
  const unsigned long now = millis();

  updateInput(startInput, now);
  updateInput(stopInput, now);
  updateInput(tankInput, now);
  updateInput(sourceInput, now);
  updateInput(eStopInput, now);

  const bool startPressed = isActiveLow(startInput); // NO button pressed
  const bool stopHealthy = isActiveLow(stopInput);   // NC contact closed
  const bool tankNotFull = isActiveLow(tankInput);   // NC contact closed
  const bool sourceWaterOK = isActiveLow(sourceInput);
  const bool eStopHealthy = isActiveLow(eStopInput);

  static bool previousStartPressed = false;
  const bool startPressedEdge = startPressed && !previousStartPressed;
  previousStartPressed = startPressed;

  // Safety conditions have priority over normal state transitions.
  if (!stopHealthy) {
    if (state != IDLE) enterState(IDLE);
    setPump(false);
    return;
  }

  if (!eStopHealthy || !sourceWaterOK) {
    if (state != FAULT) enterState(FAULT);
    setPump(false);
    return;
  }

  switch (state) {
    case IDLE:
      setPump(false);
      if (!tankNotFull) {
        enterState(FULL);
      } else if (startPressedEdge) {
        enterState(FILLING);
      }
      break;

    case FILLING:
      setPump(true);

      if (!tankNotFull) {
        enterState(FULL);
      } else if ((now - fillStartedAt) >= MAX_FILL_TIME_MS) {
        enterState(FAULT);
        Serial.println(F("FAULT REASON: maximum fill time exceeded"));
      }
      break;

    case FULL:
      setPump(false);
      if (tankNotFull) {
        enterState(IDLE);
      }
      break;

    case FAULT:
      setPump(false);
      // A fresh START press acknowledges/reset the fault only after
      // emergency stop and source-water conditions are healthy.
      if (startPressedEdge) {
        enterState(IDLE);
      }
      break;
  }
}
