#pragma once
#include <Arduino.h>
// ======================================================
//  CC1101_HW  |  warstwa sprzetowa radia (silnik radia)
//  Wspolna obsluga chipa: init, czestotliwosc, presety,
//  RSSI, tryby RX / raw. Uzywaja jej WSZYSTKIE ekrany
//  sub-ghz (skaner, capture...) - jeden kod do strojenia.
// ======================================================

void  cc_init();              // inicjalizacja chipa (w setup)

// --- czestotliwosc: presety + dostrajanie (wspolny stan) ---
void  cc_nextBand();          // nastepny preset (315->433->868->915->...)
void  cc_tuneUp();            // dostrajanie +krok
void  cc_tuneDown();          // dostrajanie -krok
float cc_getFreq();           // aktualna czestotliwosc [MHz]
void  cc_applyFreq();         // zastosuj aktualna czestotliwosc do chipa

// --- tryby ---
void  cc_modeRSSI();          // tryb pomiaru sily sygnalu
void  cc_modeRawRX(int gdo0Pin, void (*isr)()); // tryb raw: surowy sygnal na GDO0
void  cc_stopRawRX(int gdo0Pin);                // wylacz raw (odepnij przerwanie)

// --- odczyt ---
int   cc_getRSSI();           // sila sygnalu [dBm]
bool  cc_present();           // czy chip odpowiada (test SPI)
