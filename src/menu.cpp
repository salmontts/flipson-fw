#include <Arduino.h>
#include "config.h"
#include "menu.h"
#include "display.h"
#include "input.h"

static const char* m_title = "";
static const char** m_items = nullptr;
static int m_count = 0;
static int m_sel = 0;
static int m_top = 0;
static const char* m_hint = "";

void menu_begin(const char* title, const char** items, int count) {
  m_title = title;
  m_items = items;
  m_count = count;
  m_sel = 0;
  m_top = 0;
  m_hint = "";
}

void menu_setSelected(int idx) {
  if (idx < 0) idx = 0;
  if (idx >= m_count) idx = m_count - 1;
  m_sel = idx;
  // dosun widok zeby zaznaczone bylo widoczne
  if (m_sel < m_top) m_top = m_sel;
  if (m_sel >= m_top + UI_VISIBLE_ROWS) m_top = m_sel - UI_VISIBLE_ROWS + 1;
}

void menu_setHint(const char* hint) { m_hint = hint; }

int menu_selected() { return m_sel; }

// --- rysowanie ---
static void menu_draw() {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(0, 10, m_title);
    oled.drawHLine(0, 13, 128);

    for (int row = 0; row < UI_VISIBLE_ROWS; row++) {
      int i = m_top + row;
      if (i >= m_count) break;
      int y = 26 + row * 12;
      if (i == m_sel) {
        oled.drawBox(0, y - 9, 128, 11);
        oled.setDrawColor(0);
        oled.drawStr(4, y, m_items[i]);
        oled.setDrawColor(1);
      } else {
        oled.drawStr(4, y, m_items[i]);
      }
    }

    // pasek podpowiedzi (jak ustawiony)
    if (m_hint[0]) {
      oled.drawHLine(0, 52, 128);
      oled.setFont(u8g2_font_4x6_tr);
      oled.drawStr(0, 62, m_hint);
    }
  } while (oled.nextPage());
}

// --- glowna obsluga: zwraca co user zrobil ---
MenuAction menu_update() {
  static bool first = true;
  // narysuj przy pierwszym wejsciu
  if (first) { menu_draw(); first = false; }

  JoyDir d = input_getDir();

  // LEWO = cofnij (sprawdzane PIERWSZE - priorytet, to byl klucz buga)
  if (d == JOY_LEFT) { first = true; return MENU_BACK; }

  // PRAWO = akcja kontekstowa
  if (d == JOY_RIGHT) { return MENU_RIGHT; }

  // GORA/DOL = nawigacja z zawijaniem
  if (d == JOY_UP) {
    m_sel = (m_sel - 1 + m_count) % m_count;
    if (m_sel < m_top) m_top = m_sel;
    if (m_sel >= m_top + UI_VISIBLE_ROWS) m_top = m_sel - UI_VISIBLE_ROWS + 1;
    menu_draw();
  }
  if (d == JOY_DOWN) {
    m_sel = (m_sel + 1) % m_count;
    if (m_sel < m_top) m_top = m_sel;
    if (m_sel >= m_top + UI_VISIBLE_ROWS) m_top = m_sel - UI_VISIBLE_ROWS + 1;
    menu_draw();
  }

  // KLIK = wybor
  if (input_clicked()) { first = true; return MENU_SELECT; }

  return MENU_IDLE;
}