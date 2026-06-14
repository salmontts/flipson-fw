#include <Arduino.h>
#include "config.h"
#include "input.h"

void input_init() {
  pinMode(JOY_SW, INPUT_PULLUP);   // przycisk: wcisniety = LOW
  // piny analogowe (34/35) nie wymagaja pinMode
}

// --- kierunek ruchu, z opoznieniem zeby nie smigalo po liscie ---
JoyDir input_getDir() {
  static unsigned long lastMove = 0;
  if (millis() - lastMove < MOVE_DELAY) return JOY_NONE;

  int x = analogRead(JOY_X);
  int y = analogRead(JOY_Y);

  // pion ma priorytet nad poziomem (gdyby gałka byla po skosie)
  if (y < JOY_LOW)  { lastMove = millis(); return JOY_UP; }
  if (y > JOY_HIGH) { lastMove = millis(); return JOY_DOWN; }
  if (x < JOY_LOW)  { lastMove = millis(); return JOY_LEFT; }
  if (x > JOY_HIGH) { lastMove = millis(); return JOY_RIGHT; }

  return JOY_NONE;
}

// --- klik z debounce (naprawia podwojne klikniecia) ---
bool input_clicked() {
  static bool last = false;
  static unsigned long lastTime = 0;
  bool now = (digitalRead(JOY_SW) == LOW);

  // reaguj tylko na zbocze (nacisniecie) i tylko po DEBOUNCE_MS od ostatniego
  if (now && !last && (millis() - lastTime > DEBOUNCE_MS)) {
    last = now;
    lastTime = millis();
    return true;
  }
  last = now;
  return false;
}