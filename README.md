# flipson-fw

**Modularny firmware RF / IR na ESP32**

Wieloprotokołowy firmware w C++ (Arduino / PlatformIO) pisany od zera pod kieszonkowe narzędzie radiowe na ESP32. Projekt opiera się na cienkim routerze w `main.cpp`, niezależnych modułach sprzętowych i jednym wspólnym silniku interfejsu dla ekranu OLED SH1106 oraz joysticka analogowego.

> ⚠️ **Uwaga:** Projekt edukacyjny i sprzętowy. Testować wyłącznie na własnych urządzeniach i zgodnie z lokalnymi przepisami dotyczącymi pasm radiowych.

---

## Moduły i status

* **Sub-GHz (`CC1101`) — stabilny:** Skaner siły sygnału (RSSI) do namierzania aktywnej częstotliwości, surowy nasłuch (raw capture), zapis sygnałów w pamięci nieulotnej NVS/flash oraz nadawanie (replay). Obsługuje presety `315 / 433.92 / 868.35 / 915 MHz` i ręczne dostrajanie przez wspólną warstwę `cc1101_hw`.
* **Podczerwień (`IR`) — stabilny:** Przechwytywanie kodów z pilotów (NEC i pokrewne), trwały zapis w pamięci flash, ponowne nadawanie oraz usuwanie wpisów z ekranem potwierdzenia.
* **Radio 433 MHz (`FS1000A`) — legacy / w testach:** Surowy pomiar czasów zboczy na przerwaniach z zapisem do flasha i odtwarzaniem. Moduł zachowany referencyjnie — docelową obsługę pasma 433 MHz przejmuje transceiver `CC1101`.

---

## Specyfikacja sprzętowa

| Komponent | Model | Rola w układzie |
| :--- | :--- | :--- |
| **Mikrokontroler** | ESP32-DevKitC V4 (WROOM-32D) | Jednostka główna, pamięć NVS/flash, WiFi/BT |
| **Wyświetlacz** | OLED SH1106 1.3" (I2C) | Interfejs użytkownika |
| **Sterowanie** | Joystick analogowy z przyciskiem | Nawigacja po listach i akcje kontekstowe |
| **Transceiver Sub-GHz** | CC1101 (pasmo 300–928 MHz) | Skaner RSSI, raw capture i replay |
| **Tor IR** | VS1838B (38 kHz) + KY-005 (940 nm) | Odbiór i nadawanie sygnałów podczerwieni |
| **Tor 433 MHz (legacy)** | FS1000A + odbiornik ASK/OOK | Prosty tor testowy 433 MHz |

Pełna rozpiska wyprowadzeń GPIO znajduje się w pliku **[PINOUT.md](PINOUT.md)**.

---

## Architektura

`main.cpp` pełni wyłącznie rolę routera: inicjalizuje sprzęt i przekazuje sterowanie pętli `loop()` do aktywnego modułu wystawianego przez jednolity interfejs czterech funkcji (`*_init()`, `*_open()`, `*_run()`, `*_isActive()`). Rysowanie list, przewijanie i obsługa joysticka z debouncingiem siedzą w jednym silniku `menu`.

```text
src/
├── config.h             # Definicje pinów GPIO i stałych sprzętowych
├── input.h / .cpp       # Odczyt osi joysticka, mapowanie kierunków i debounce przycisku
├── display.h / .cpp     # Obsługa OLED SH1106, komunikaty toast i ekrany potwierdzeń
├── menu.h / .cpp        # Wspólny silnik list i nawigacji (SELECT / BACK / RIGHT / IDLE)
├── main.cpp             # Menu główne i przekazywanie pętli loop() do aktywnego modułu
├── ir/
│   └── ir_module.h/.cpp # Przechwytywanie, bank w pamięci flash i nadawanie IR
├── rf433/
│   └── rf433_module.*   # Surowy capture/replay 433 MHz na przerwaniach (FS1000A)
└── subghz/
    ├── subghz_module.*  # Podmenu modułu CC1101 (Nasłuch / Wyślij / Skaner)
    ├── cc1101_hw.h/.cpp # Warstwa sprzętowa CC1101: inicjalizacja, częstotliwości, RSSI, RX/TX
    ├── sg_scanner.*     # Ekran skanera RSSI
    └── sg_capture.*     # Nagrywanie raw, replay i obsługa banku sygnałów w NVS
```

| Ruch joysticka | Akcja w interfejsie |
| :--- | :--- |
| **Góra / Dół** | Nawigacja po pozycjach listy |
| **Klik** | Zatwierdzenie wyboru / uruchomienie akcji |
| **Lewo** | Powrót o jeden poziom wyżej |
| **Prawo** | Akcja kontekstowa (np. usunięcie zapisanego sygnału) |

---

## Kompilacja i wgrywanie

Projekt budowany jest w środowisku PlatformIO (`framework = arduino`, `board = esp32dev`). Zależności (`olikraus/U8g2`, `crankyoldgit/IRremoteESP8266`, `lsatan/SmartRC-CC1101-Driver-Lib`) pobierają się automatycznie przy pierwszej kompilacji:

```sh
pio run                   # kompilacja firmware
pio run --target upload   # wgranie na ESP32 (port szeregowy ustawisz w platformio.ini)
pio device monitor        # monitor portu szeregowego (115200 baud)
```

---

## Roadmapa

- [x] Wspólny silnik UI (OLED SH1106 + joystick) i modularny router w `main.cpp`
- [x] Moduł IR z trwałym zapisem w pamięci flash
- [x] Moduł Sub-GHz na `CC1101` (skaner RSSI, raw capture, replay w pasmach 315–915 MHz)
- [x] Wydzielenie wspólnej warstwy sprzętowej `cc1101_hw`
- [ ] Rozpoznawanie modulacji i popularnych protokołów Sub-GHz
- [ ] Widok widma (waterfall) na ekranie OLED dla `CC1101`
- [ ] Moduł NFC / RFID (`PN532`) oraz moduł diagnostyki WiFi
- [ ] Obsługa kart microSD do eksportu banków sygnałów
- [ ] Zasilanie z ogniwa Li-Pol (`TP4056`) i wydruk obudowy
