#define BLYNK_PRINT Serial

#define BLYNK_TEMPLATE_ID "TMPL3tagljGCR"
#define BLYNK_TEMPLATE_NAME "Smart Bed Room"
#define BLYNK_AUTH_TOKEN "4mlHEpf_0oJXMxzNRx4hdQl9fIGGYXqZ"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <Preferences.h>

Preferences prefs;

// WiFi credentials
char ssid[] = "ACT-ai_101787428639";
char pass[] = "74443054";

// Relay Pins
int relayPins[4] = {23, 22, 21, 19};

// Switch Pins
int switchPins[4] = {13, 12, 14, 27};

// States
bool relayState[4];
bool lastSwitchState[4];

// Debounce
unsigned long lastDebounceTime[4] = {0, 0, 0, 0};
const int debounceDelay = 200;

BlynkTimer timer;

// ---------- SAVE STATES ----------
void saveStates() {
  prefs.putBool("R1", relayState[0]);
  prefs.putBool("R2", relayState[1]);
  prefs.putBool("R3", relayState[2]);
  prefs.putBool("R4", relayState[3]);
}

// ---------- APPLY RELAY ----------
void applyRelay(int pin, bool state) {
  digitalWrite(pin, state ? LOW : HIGH); // Active LOW relay
}

// ---------- CONTROL RELAY ----------
void controlRelay(int i, bool state) {
  relayState[i] = state;
  applyRelay(relayPins[i], relayState[i]);
  Blynk.virtualWrite(i + 1, relayState[i]);
  saveStates();
}

// ---------- READ SWITCHES ----------
void readSwitches() {
  for (int i = 0; i < 4; i++) {
    bool currentState = digitalRead(switchPins[i]);

    if (currentState != lastSwitchState[i]) {
      if ((millis() - lastDebounceTime[i]) > debounceDelay) {

        // Button Pressed (LOW because INPUT_PULLUP)
        if (currentState == LOW) {
          relayState[i] = !relayState[i];
          applyRelay(relayPins[i], relayState[i]);
          Blynk.virtualWrite(i + 1, relayState[i]);
          saveStates();
        }

        lastDebounceTime[i] = millis();
      }
    }

    lastSwitchState[i] = currentState;
  }
}

// ---------- BLYNK CONTROLS ----------
BLYNK_WRITE(V1) { controlRelay(0, param.asInt()); }
BLYNK_WRITE(V2) { controlRelay(1, param.asInt()); }
BLYNK_WRITE(V3) { controlRelay(2, param.asInt()); }
BLYNK_WRITE(V4) { controlRelay(3, param.asInt()); }

// ---------- BLYNK CONNECT ----------
BLYNK_CONNECTED() {
  // Send current state to app (NO sync conflict)
  Blynk.virtualWrite(V1, relayState[0]);
  Blynk.virtualWrite(V2, relayState[1]);
  Blynk.virtualWrite(V3, relayState[2]);
  Blynk.virtualWrite(V4, relayState[3]);
}

void setup() {
  Serial.begin(115200);

  // Set relay pins
  for (int i = 0; i < 4; i++) {
    pinMode(relayPins[i], OUTPUT);
  }

  // Set switch pins
  for (int i = 0; i < 4; i++) {
    pinMode(switchPins[i], INPUT_PULLUP);
    lastSwitchState[i] = HIGH;
  }

  // Start Preferences
  prefs.begin("relayState", false);

  // Load saved states
  relayState[0] = prefs.getBool("R1", false);
  relayState[1] = prefs.getBool("R2", false);
  relayState[2] = prefs.getBool("R3", false);
  relayState[3] = prefs.getBool("R4", false);

  // Apply states
  for (int i = 0; i < 4; i++) {
    applyRelay(relayPins[i], relayState[i]);
  }

  // Start Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Timer for switches
  timer.setInterval(100L, readSwitches);
}

void loop() {
  Blynk.run();
  timer.run();
}