# PINOUT — Flipson-FW

Mapa wszystkich połączeń. Zasada bezpieczeństwa: **wpinaj moduły przy
odłączonym USB**, sprawdź dwa razy, dopiero potem podłącz zasilanie.

Wszystkie moduły zasilane z **3V3** ESP32 (nie 5V) — wtedy linie danych są
na 3.3V i są bezpieczne dla pinów ESP. Konwerter poziomów (TXS0108E)
potrzebny dopiero przy modułach wymagających 5V.

---

## ESP32-DevKitC V4 (ESP32-WROOM-32D)

Cały układ działa na **3.3V**. Piny GPIO **nie są 5V-tolerant**.

### Szyny zasilania (płytka stykowa)

| ESP32  | Szyna na płytce |
|--------|-----------------|
| 3V3    | szyna `+`       |
| GND    | szyna `–`       |

Z szyn zasilają się wszystkie moduły — jedno źródło 3V3 rozdzielone na wiele
odbiorników.

---

## OLED SH1106 1.3" (I2C)

Uwaga: ten egzemplarz ma piny opisane `VCC GND SCK SDA` — `SCK` = linia
zegara I2C (czyli to samo co `SCL`).

| OLED | ESP32      | Uwaga                |
|------|------------|----------------------|
| VCC  | szyna `+`  | 3.3V                 |
| GND  | szyna `–`  |                      |
| SCK  | GPIO22     | zegar I2C (= SCL)    |
| SDA  | GPIO21     | dane I2C             |

Adres I2C: **0x3C**. Sterownik U8g2: konstruktor `..._2_` (stronicowy) —
ten ożywił ekran; pełnobuforowy `..._F_` zostawiał czarny ekran.

---

## Joystick analogowy + przycisk

Piny opisane na module: `GND +5V VRX VRY SW`. Mimo "+5V" zasilamy z **3.3V**
(joystick to potencjometr, sygnał wtedy w bezpiecznym zakresie 0–3.3V).

| Joystick | ESP32      | Uwaga                          |
|----------|------------|--------------------------------|
| GND      | szyna `–`  |                                |
| +5V      | szyna `+`  | podłączone do 3.3V, nie 5V     |
| VRX      | GPIO34     | oś X (lewo/prawo) — tylko wejście |
| VRY      | GPIO35     | oś Y (góra/dół) — tylko wejście   |
| SW       | GPIO32     | przycisk (klik), pull-up w kodzie |

GPIO34/35 to piny wejściowe bez pull-upa — idealne pod analogowe osie.
Progi w `config.h`: `JOY_LOW` / `JOY_HIGH` (martwa strefa wokół spoczynku).

---

## IR — odbiornik VS1838B

Piny zależnie od egzemplarza opisane `- R Y` / `G R S` itp. Środkowy = VCC.

| VS1838B          | ESP32      |
|------------------|------------|
| GND (`G` / `-`)  | szyna `–`  |
| VCC (`R`, środek)| szyna `+`  |
| OUT (`Y` / `S`)  | GPIO15     |

Uwaga: niezasilony lub luźno wpięty czujnik zostawia pin "pływający" i ESP
łapie szum (UNKNOWN bez końca). Pewny kontakt VCC = czysty odczyt.

---

## IR — nadajnik KY-005

| KY-005       | ESP32      |
|--------------|------------|
| GND (`-`)    | szyna `–`  |
| Sygnał (`S`) | GPIO4      |
| środkowy     | — (NC)     |

Dioda IR nie świeci widzialnie. Test nadawania: popatrz na nią przez aparat
telefonu (najlepiej przednią kamerką) — widać fioletowe miganie.

---

## 433 MHz — nadajnik FS1000A + odbiornik

Test na 3.3V (mały zasięg). Docelowo nadajnik na 5V przez konwerter
TXS0108E — wtedy odbiornik DATA też przez konwerter (oddaje 5V do ESP).

Nadajnik FS1000A (`DATA VCC GND`):

| FS1000A | ESP32      |
|---------|------------|
| DATA    | GPIO17     |
| VCC     | szyna `+`  |
| GND     | szyna `–`  |

Odbiornik (4 piny `VCC DATA DATA GND`, używamy jednego DATA):

| Odbiornik | ESP32      |
|-----------|------------|
| VCC       | szyna `+`  |
| DATA      | GPIO16     |
| GND       | szyna `–`  |

Uwaga: tani odbiornik superregeneracyjny ciągle łapie szum gdy brak
sygnału (AGC podkręca czułość). Prawdziwy sygnał z pilota góruje nad szumem.
Moduł używa surowego capture (pomiar czasów zbocz przez przerwanie),
nie gotowej biblioteki — łapie dowolny protokół, także nieznany.

---

## Sub-GHz — CC1101 868MHz Module (SPI)

Programowalny transceiver 300-928 MHz. **Zasilanie 3.3V, NIE 5V!**
Linie SPI z ESP (3.3V) bezpośrednio — konwerter NIE potrzebny.

Pady na module (lewa krawędź z góry): `VCC GND MOSI SCLK MISO GDO2 GDO0 CSN`
Prawa krawędź: `GND ANT GND` — antena (sprężynka) do pada **ANT**.

| CC1101 | ESP32   | Uwaga                        |
|--------|---------|------------------------------|
| VCC    | 3V3     | **3.3V! 5V zabije chip**     |
| GND    | GND     |                              |
| MOSI   | GPIO23  | SPI dane do chipa            |
| SCLK   | GPIO18  | SPI zegar                    |
| MISO   | GPIO19  | SPI dane z chipa             |
| GDO2   | GPIO27  | wyjście statusu (opcjonalne) |
| GDO0   | GPIO2   | raw sygnał / przerwanie RX   |
| CSN    | GPIO5   | SPI chip select              |
| ANT    | sprężynka | antena ćwierćfalowa 868     |

Test komunikacji: odczyt rejestru wersji chipa powinien dać `0x14`.
GDO0 na GPIO2 (strap pin) — działa jako przerwanie; gdyby psuł boot,
przenieść na GPIO25/26.

Nadawanie (replay) **wymaga podłączonej anteny** — TX bez anteny
może uszkodzić stopień mocy.

---

## Zestawienie zajętych pinów

| GPIO   | Funkcja            |
|--------|--------------------|
| 2      | CC1101 GDO0 (raw)  |
| 4      | IR nadajnik (TX)   |
| 5      | CC1101 CSN         |
| 15     | IR odbiornik (RX)  |
| 16     | 433 odbiornik (RX) |
| 17     | 433 nadajnik (TX)  |
| 18     | CC1101 SCLK        |
| 19     | CC1101 MISO        |
| 21     | OLED SDA           |
| 22     | OLED SCL/SCK       |
| 23     | CC1101 MOSI        |
| 27     | CC1101 GDO2        |
| 32     | Joystick przycisk  |
| 34     | Joystick oś X      |
| 35     | Joystick oś Y      |

### Wolne / zarezerwowane pod przyszłe moduły

PN532 (I2C — dzieli 21/22 z OLED, własny adres), microSD (SPI — dzieli
18/19/23 z CC1101, własny CS). Piny CS/IRQ dobierzemy przy dokładaniu.
