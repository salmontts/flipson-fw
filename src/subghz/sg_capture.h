#pragma once
// ====== Capture/Nasluch + Wyslij (schemat jak IR) ======
// Nasluch: lapie sygnal raw -> zapis do NVS jako SUB_xx
// Wyslij: lista zapisanych -> wybierz -> nadaj (replay)

void capture_enterListen();   // wejscie w nasluch
void capture_enterList();     // wejscie w liste wyslij
bool capture_runListen();     // true = wyjsc do podmenu
bool capture_runList();       // true = wyjsc do podmenu
