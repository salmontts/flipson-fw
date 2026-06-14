#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "input.h"

// jedyna instancja ekranu w calym programie
U8G2_SH1106_128X64_NONAME_2_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

void display_init() {
  oled.setI2CAddress(OLED_ADDR * 2);   // U8g2 chce adres przesuniety o bit
  oled.begin();
}

void display_drawList(const char* title, const char** items, int len, int sel, int top) {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(0, 10, title);
    oled.drawHLine(0, 13, 128);

    for (int row = 0; row < UI_VISIBLE_ROWS; row++) {
      int i = top + row;
      if (i >= len) break;
      int y = 26 + row * 12;
      if (i == sel) {
        oled.drawBox(0, y - 9, 128, 11);   // podswietlenie
        oled.setDrawColor(0);
        oled.drawStr(4, y, items[i]);
        oled.setDrawColor(1);
      } else {
        oled.drawStr(4, y, items[i]);
      }
    }
  } while (oled.nextPage());
}

void display_toast(const char* line1, const char* line2, int ms) {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(0, 28, line1);
    if (line2[0]) oled.drawStr(0, 44, line2);
  } while (oled.nextPage());
  delay(ms);
}

bool display_confirm(const char* question) {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(0, 20, question);
    oled.drawStr(0, 40, "KLIK = tak");
    oled.drawStr(0, 54, "LEWO = nie");
  } while (oled.nextPage());

  // czekaj na decyzje
  while (true) {
    if (input_clicked()) return true;           // potwierdzono
    if (input_getDir() == JOY_LEFT) return false; // anulowano
    delay(20);
  }
}