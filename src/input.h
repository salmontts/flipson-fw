#pragma once
// ======================================================
//  INPUT  |  obsluga joysticka
//  Czyta kierunki i przycisk, z debounce.
//  Reszta kodu nie dotyka analogRead - woła tylko te funkcje.
// ======================================================

// kierunki ruchu joysticka
enum JoyDir { JOY_NONE, JOY_UP, JOY_DOWN, JOY_LEFT, JOY_RIGHT };

void input_init();          // inicjalizacja pinow (w setup)
JoyDir input_getDir();      // zwraca kierunek ruchu (z opoznieniem MOVE_DELAY)
bool input_clicked();       // true gdy klik (z debounce DEBOUNCE_MS)