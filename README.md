# Flipson-FW

Wieloprotokołowe urządzenie hobbystyczne oparte na ESP32 — własna wersja
"Flippera" budowana od zera. Firmware napisany w C++ (Arduino / PlatformIO),
modularny, z jednym wspólnym silnikiem interfejsu.

Status: **moduły IR i Sub-GHz (CC1101) działają**, **433 MHz (FS1000A)
w fazie testów** — przechwytywanie, zapis do pamięci flash, odtwarzanie.
Kolejne moduły (NFC, WiFi) są w planie i podpina się je jako "klocki"
do gotowego szkieletu.

> Projekt edukacyjny. Używaj wyłącznie na własnym sprzęcie i własnych sieciach.

---

## Co już potrafi

- **Menu** sterowane joystickiem analogowym, jeden spójny silnik nawigacji
- **Podczerwień (IR):**
  - Nasłuch — przechwytuje kod z dowolnego pilota (NEC i pokrewne)
  - Zapis — sygnały trafiają do pamięci flash i **przeżywają reset/odłączenie**
  - Wyślij — lista zapisanych, wybór i nadawanie (z powtórzeniem dla pewności)
  - Usuwanie zapisanych z potwierdzeniem
- **433 MHz (radio) — w fazie testów:**
  - Nasłuch — surowy capture (pomiar czasów zbocz przez przerwanie),
    łapie dowolny protokół, także nieznany
  - Zapis do pamięci flash, lista, nadawanie, usuwanie
  - Ten sam wzorzec interfejsu co IR
  - Odbiór/zapis działa; filtr szumu i tryb rc-switch do dopracowania
  - Uwaga: moduł CC1101 robi 433 lepiej — FS1000A traktowany jako legacy
- **Sub-GHz (CC1101 — programowalny transceiver):**
  - Nasłuch — surowy capture na wybranej częstotliwości
  - Wyślij — lista zapisanych, wybór, replay (nadawanie)
  - Skaner RSSI — pomiar siły sygnału = namierzanie częstotliwości
  - Presety pasm: 315 / 433.92 / 868.35 / 915 MHz + dostrajanie
  - Zapis do pamięci flash, usuwanie z potwierdzeniem
  - Wspólna warstwa sprzętowa (`cc1101_hw`) dla wszystkich ekranów

---

## Sprzęt

| Element            | Model                       | Rola                          |
|--------------------|-----------------------------|-------------------------------|
| Mikrokontroler     | ESP32-DevKitC V4 (WROOM-32D)| mózg, WiFi + BT               |
| Ekran              | OLED SH1106 1.3" (I2C)      | interfejs                     |
| Sterowanie         | Joystick analogowy + przycisk| nawigacja                    |
| Odbiornik IR       | VS1838B (38 kHz)            | przechwytywanie pilotów       |
| Nadajnik IR        | KY-005 (940 nm)             | odtwarzanie kodów             |
| Radio 433 MHz      | FS1000A + odbiornik         | capture / replay 433 (legacy) |
| Sub-GHz            | CC1101 868MHz + antena 868  | 300-928 MHz: skan/capture/replay |

Pełna mapa połączeń: zobacz **[PINOUT.md](PINOUT.md)**.

W planie (części już są): CC1101 868 MHz,
PN532 (NFC/RFID), czytnik microSD, zasilanie z akumulatora Li-Pol + TP4056.

---

## Budowa i wgrywanie

Projekt PlatformIO pod ESP32 (Arduino framework).

```bash
# w katalogu projektu:
pio run                 # kompilacja
pio run --target upload # wgranie na ESP32
pio device monitor      # podgląd Serial (115200)
```

Albo z poziomu VS Code: ikony PlatformIO na dolnym pasku (Build / Upload / Monitor).

Port ustawiony w `platformio.ini` (obecnie `COM7`) — zmień na swój, jeśli inny.

Biblioteki (instalują się same przy pierwszym buildzie):
- `olikraus/U8g2` — obsługa OLED SH1106
- `crankyoldgit/IRremoteESP8266` — przechwytywanie i nadawanie IR
- `lsatan/SmartRC-CC1101-Driver-Lib` — obsługa transceivera CC1101

---

## Architektura — jak to jest poukładane

Główna idea: **cienki `main`, samodzielne moduły, jeden wspólny silnik UI.**
`main.cpp` nie wie *jak* działa IR — wie tylko, że istnieje moduł, który sam
się obsługuje. Dzięki temu dodanie nowego modułu prawie nie rusza `main`.

```
src/
├── config.h          Wszystkie piny i stałe w jednym miejscu.
│                     Dodajesz moduł? Dopisujesz jego piny TUTAJ.
│
├── input.h / .cpp    Joystick: czyta osie i przycisk, zwraca czyste
│                     kierunki (UP/DOWN/LEFT/RIGHT) i klik z debounce.
│                     Reszta kodu nie dotyka analogRead().
│
├── display.h / .cpp  Ekran: inicjalizacja OLED + wspólne rysowanie
│                     (toast, ekran potwierdzenia TAK/NIE).
│
├── menu.h / .cpp     SILNIK MENU. Uniwersalna nawigacja po liście:
│                     góra/dół/klik/lewo/prawo, scroll, podświetlenie.
│                     Napisany RAZ — używają go wszystkie ekrany.
│                     Zwraca akcję: SELECT / BACK / RIGHT / IDLE.
│
├── main.cpp          ROUTER. setup() + loop(). Trzyma menu główne,
│                     oddaje sterowanie aktywnemu modułowi, po wyjściu
│                     z modułu wraca do menu głównego.
│
├── ir/
│   ├── ir_module.h   Interfejs modułu (4 funkcje: init/open/run/isActive)
│   └── ir_module.cpp Cała logika IR: sprzęt, bank w flash, ekrany.  [DZIAŁA]
│
├── rf433/
│   ├── rf433_module.h   Interfejs (taki sam wzorzec co IR)
│   └── rf433_module.cpp Surowy capture 433 przez przerwanie.  [W TESTACH]
│                    FS1000A - legacy, CC1101 robi 433 lepiej.
│
└── subghz/           Modul CC1101 - podzielony na podmoduly:  [DZIAŁA]
    ├── subghz_module.cpp  Cienki router: podmenu Nasluch/Wyslij/Skaner
    ├── cc1101_hw.h/.cpp   Silnik radia: init, freq, presety, RSSI,
    │                      tryb RX/raw. Wspólny dla wszystkich ekranów.
    ├── sg_scanner.h/.cpp  Ekran skanera RSSI (namierzanie częstotliwości)
    └── sg_capture.h/.cpp  Nasluch (capture raw) + Wyslij (replay), bank NVS
```

### Jak moduły gadają z main

Każdy moduł wystawia cztery funkcje:

```cpp
void modul_init();      // raz w setup() — inicjalizacja sprzętu
void modul_open();      // wejście w moduł (z menu głównego)
void modul_run();       // wołane w loop() gdy moduł aktywny
bool modul_isActive();  // czy moduł trzyma sterowanie
```

`main` w pętli sprawdza `isActive()` — jeśli moduł aktywny, oddaje mu cały
`loop()` przez `run()`. Moduł rządzi sobą sam, dopóki user nie cofnie (lewo),
co ustawia go z powrotem na nieaktywny.

### Silnik menu — wzorzec użycia

Ekran-lista nie czyta joysticka ręcznie. Mówi silnikowi co pokazać i pyta,
co user zrobił:

```cpp
menu_begin("TYTUL", pozycje, ile);      // przygotuj listę
menu_setHint("klik:wybierz  L:wroc");   // pasek podpowiedzi (opcjonalnie)

// w pętli:
MenuAction a = menu_update();           // rysuje + obsługuje joystick
if (a == MENU_SELECT) { /* menu_selected() = która pozycja */ }
if (a == MENU_BACK)   { /* cofnięto (lewo) */ }
if (a == MENU_RIGHT)  { /* akcja kontekstowa (prawo) */ }
```

Dzięki temu nawigacja jest **identyczna wszędzie** — jeden kod, zero
rozjechanych zachowań między ekranami.

---

## Sterowanie (standard w całym Flipsonie)

| Ruch       | Akcja                          |
|------------|--------------------------------|
| Góra / Dół | nawigacja po liście            |
| Klik       | zatwierdź / wejdź / wykonaj    |
| Lewo       | cofnij o poziom                |
| Prawo      | akcja kontekstowa (np. usuń)   |

---

## Jak dodać nowy moduł (np. 433 MHz)

1. Dopisz piny modułu w `config.h`.
2. Utwórz `src/rf433/rf433_module.h` i `.cpp` — skopiuj wzorzec z `ir/`.
   Wystaw cztery funkcje: `rf433_init/open/run/isActive`.
3. W `main.cpp` odkomentuj/dodaj trzy linie:
   - `rf433_init();` w `setup()`
   - obsługę `rf433_isActive()` / `rf433_run()` w `loop()`
   - `case` w switchu menu głównego → `rf433_open()`

Reszta (nawigacja, rysowanie, debounce) jest już gotowa w silniku.

---

## Roadmapa

- [x] Szkielet: ekran + joystick + menu
- [x] Refaktor na moduły + wspólny silnik UI
- [x] Moduł IR: nasłuch / zapis / wysyłka / usuwanie
- [x] Moduł 433 MHz (raw capture / replay) — FS1000A, legacy
- [x] Moduł Sub-GHz CC1101 (skaner RSSI + capture + replay, 315-915 MHz)
- [x] Podział Sub-GHz na podmoduly (cc1101_hw + ekrany)
- [ ] Analiza sygnałów (rozpoznawanie modulacji / protokołu)
- [ ] Waterfall / wykres widma na CC1101
- [ ] Moduł NFC (PN532)
- [ ] Moduł WiFi
- [ ] Zapis na microSD (eksport baz sygnałów)
- [ ] Zasilanie bateryjne + obudowa
- [ ] Dopieszczenie UI (fonty, ikony, splash screen)
- [ ] CLAUDE.md — instrukcja rozwijania projektu z pomocą AI
      (kontekst + wzorzec modułu do wklejenia, żeby każdy mógł dorobić swój)
