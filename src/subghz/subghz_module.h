#pragma once
// ======================================================
//  SUB-GHZ MODULE  |  CC1101 868 MHz transceiver
//  Na start: skaner RSSI (pomiar sily sygnalu = namierzanie
//  czestotliwosci na ktorej cos nadaje).
//  Ten sam wzorzec interfejsu co IR / 433.
// ======================================================

void subghz_init();       // inicjalizacja CC1101 (w setup)
void subghz_open();        // wejscie w modul (podmenu)
void subghz_run();         // obsluga - wolane w loop gdy aktywny
bool subghz_isActive();    // czy modul trzyma sterowanie
