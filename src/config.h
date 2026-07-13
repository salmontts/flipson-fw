#pragma once
// ======================================================
//  FLIPSON-FW  |  konfiguracja globalna
//  Wszystkie piny i stale w jednym miejscu.
//  Dodajesz modul? Dopisz jego piny tutaj.
// ======================================================

// ---------- OLED (I2C, SH1106 128x64) ----------
#define OLED_SDA       21
#define OLED_SCL       22
#define OLED_ADDR      0x3C

// ---------- JOYSTICK ----------
#define JOY_X          34      // os X (analog) - lewo/prawo
#define JOY_Y          35      // os Y (analog) - gora/dol
#define JOY_SW         32      // przycisk (klik)

// progi analogowe joysticka (0..4095, srodek ~1900)
#define JOY_LOW        700    // ponizej = gora / lewo
#define JOY_HIGH       3200    // powyzej = dol / prawo

// ---------- IR ----------
#define IR_RECV_PIN    15      // odbiornik VS1838B
#define IR_SEND_PIN    4       // nadajnik KY-005
#define IR_MAX         10      // ile sygnalow pamietac
#define IR_REPEAT      3       // ile razy powtarzac przy nadawaniu

// ---------- 433 MHz (FS1000A nadajnik + odbiornik) ----------
#define RF433_RX_PIN   16      // odbiornik DATA -> ESP
#define RF433_TX_PIN   17      // ESP -> nadajnik DATA
#define RF433_MAX      10      // ile sygnalow pamietac
#define RF433_MAX_EDGES 256    // max zbocz w jednym przechwyceniu (dlugosc ramki)
#define RF433_REPEAT   5       // ile razy powtarzac przy nadawaniu

// ---------- CC1101 (Sub-GHz, SPI - VSPI) ----------
#define CC_SCK         18      // SPI zegar
#define CC_MISO        19      // SPI dane z chipa
#define CC_MOSI        23      // SPI dane do chipa
#define CC_CSN         5       // SPI chip select
#define CC_GDO0        2       // wyjscie statusu/przerwanie (RX/TX)
#define CC_GDO2        27      // drugie wyjscie statusu
#define CC_FREQ        868.0   // domyslna czestotliwosc [MHz] - pod antene 868

// ---------- UI ----------
#define UI_VISIBLE_ROWS  4     // ile pozycji listy naraz na ekranie
#define MOVE_DELAY       200   // ms miedzy ruchami joysticka
#define DEBOUNCE_MS      250   // ms blokady po kliku (anty-podwojny klik)