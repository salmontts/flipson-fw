#pragma once
// ======================================================
//  RF433 MODULE  |  433 MHz: nasluch + nadawanie (surowy capture)
//  Nie uzywa gotowej biblioteki - sami mierzymy czasy zbocz sygnalu.
//  Ten sam wzorzec interfejsu co modul IR.
// ======================================================

void rf433_init();       // inicjalizacja (w setup): piny, przerwanie RX
void rf433_open();        // wejscie w modul (pokazuje podmenu)
void rf433_run();         // obsluga modulu - wolane w loop gdy aktywny
bool rf433_isActive();    // czy modul trzyma sterowanie
