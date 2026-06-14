#pragma once
#include <U8g2lib.h>
// ======================================================
//  DISPLAY  |  wspolne rysowanie ekranu
//  Inicjalizacja OLED + funkcje rysujace z ktorych
//  korzystaja wszystkie moduly (listy, toast, naglowek).
// ======================================================

extern U8G2_SH1106_128X64_NONAME_2_HW_I2C oled;  // globalny obiekt ekranu

void display_init();

// rysuje liste pozycji z naglowkiem i podswietleniem zaznaczonej
void display_drawList(const char* title, const char** items, int len, int sel, int top);

// krotki komunikat na srodku (np. "Zapisano!"), trzyma sie ~ms
void display_toast(const char* line1, const char* line2 = "", int ms = 1000);

// ekran TAK/NIE (zwraca true jesli potwierdzono klikiem, false jak anulowano lewem)
bool display_confirm(const char* question);