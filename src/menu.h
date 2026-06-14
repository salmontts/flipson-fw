#pragma once
// ======================================================
//  MENU ENGINE  |  jeden silnik nawigacji dla calego Flipsona
//  Oparty na logice z IR_LIST ktora dzialala czysto.
//  Kazdy ekran-lista uzywa tego samego kodu => jedna nawigacja,
//  zero rozjechanych "cofan".
// ======================================================

// co user zrobil w menu (zwracane przez menu_update)
enum MenuAction {
  MENU_IDLE,      // nic
  MENU_SELECT,    // klik na pozycji (sprawdz menu_selected())
  MENU_BACK,      // cofniecie (lewo)
  MENU_RIGHT      // akcja kontekstowa (prawo) - np. usun
};

// przygotuj menu: tytul, tablica pozycji, ile ich
void menu_begin(const char* title, const char** items, int count);

// wywoluj w loop: obsluguje gore/dol/klik/lewo/prawo, rysuje, zwraca akcje
MenuAction menu_update();

// ktora pozycja jest aktualnie zaznaczona (0..count-1)
int menu_selected();

// ustaw zaznaczenie recznie (np. po wejsciu w ekran)
void menu_setSelected(int idx);

// ustaw pasek podpowiedzi na dole (np. "klik:wyslij L:wroc P:usun")
void menu_setHint(const char* hint);