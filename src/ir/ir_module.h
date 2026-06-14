#pragma once
// ======================================================
//  IR MODULE  |  podczerwien: nasluch + nadawanie
//  Cala logika IR (capture, zapis NVS, lista, wysylka).
//  Main tylko woła ir_open() i odpala obsluge.
// ======================================================

void ir_init();    // inicjalizacja (w setup): odbiornik, nadajnik, wczytanie banku
void ir_open();    // wejscie w modul IR (pokazuje podmenu)
void ir_run();     // obsluga modulu - wołane w loop gdy jestesmy w IR
bool ir_isActive(); // czy modul jest aktywny (czy main ma oddac sterowanie)