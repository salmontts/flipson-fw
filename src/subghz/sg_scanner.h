#pragma once
// ====== Ekran skanera RSSI ======
// enterScanner() - wejscie, scanner_run() zwraca true gdy wyjsc (lewo)
void scanner_enter();
bool scanner_run();   // true = uzytkownik chce wyjsc (powrot do podmenu)
