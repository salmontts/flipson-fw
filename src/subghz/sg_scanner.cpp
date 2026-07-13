#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "input.h"
#include "cc1101_hw.h"
#include "sg_scanner.h"

// ====== Skaner RSSI ======
// Mierzy sile sygnalu na aktualnej czestotliwosci (z cc1101_hw).
// Prawo = nastepne pasmo, gora/dol = dostrajanie, lewo = powrot.

static int   rssiPeak = -120;
static float peakFreq = 0;

void scanner_enter() {
  rssiPeak = -120;
  peakFreq = 0;
  cc_modeRSSI();
}

static void draw(int rssi) {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tr);
    char hdr[24];
    snprintf(hdr, sizeof(hdr), "%.2f MHz", cc_getFreq());
    oled.drawStr(0, 10, hdr);
    oled.drawHLine(0, 13, 128);

    char line[24];
    snprintf(line, sizeof(line), "RSSI: %d dBm", rssi);
    oled.setFont(u8g2_font_5x8_tr);
    oled.drawStr(0, 26, line);

    int barW = map(rssi, -100, -30, 0, 128);
    if (barW < 0) barW = 0;
    if (barW > 128) barW = 128;
    oled.drawFrame(0, 30, 128, 10);
    oled.drawBox(0, 30, barW, 10);

    char pk[24];
    snprintf(pk, sizeof(pk), "Peak:%d @%.2f", rssiPeak, peakFreq);
    oled.drawStr(0, 50, pk);

    oled.setFont(u8g2_font_4x6_tr);
    oled.drawStr(0, 62, "P:pasmo GD:stroj klik:reset L:wroc");
  } while (oled.nextPage());
}

bool scanner_run() {
  JoyDir d = input_getDir();

  if (d == JOY_LEFT) return true;             // powrot

  if (d == JOY_RIGHT) { cc_nextBand(); rssiPeak = -120; peakFreq = 0; }
  if (d == JOY_UP)    { cc_tuneUp(); }
  if (d == JOY_DOWN)  { cc_tuneDown(); }

  if (input_clicked()) { rssiPeak = -120; peakFreq = 0; }

  int rssi = cc_getRSSI();
  if (rssi > rssiPeak) { rssiPeak = rssi; peakFreq = cc_getFreq(); }

  draw(rssi);
  delay(60);
  return false;
}
