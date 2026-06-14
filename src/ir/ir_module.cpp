#include <Arduino.h>
#include <Preferences.h>
#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRsend.h>
#include <IRutils.h>
#include "config.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "ir_module.h"

// ====== SPRZET ======
static IRrecv irrecv(IR_RECV_PIN, 1024, 15, true);
static IRsend irsend(IR_SEND_PIN);
static decode_results results;

// ====== BANK ZAPISANYCH SYGNALOW (flash) ======
static Preferences prefs;

struct IRCode {
  uint32_t value;
  uint16_t bits;
  uint8_t  protocol;
  bool     used;
};
static IRCode bank[IR_MAX];

static void saveBank() {
  prefs.begin("flipson", false);
  prefs.putBytes("irbank", bank, sizeof(bank));
  prefs.end();
}
static void loadBank() {
  prefs.begin("flipson", true);
  if (prefs.isKey("irbank")) prefs.getBytes("irbank", bank, sizeof(bank));
  prefs.end();
}
static int freeSlot() {
  for (int i = 0; i < IR_MAX; i++) if (!bank[i].used) return i;
  return -1;
}
static int countSaved() {
  int n = 0;
  for (int i = 0; i < IR_MAX; i++) if (bank[i].used) n++;
  return n;
}

// ====== STAN MODULU ======
enum IrScreen { IR_MENU, IR_LISTEN, IR_LIST, IR_DONE };
static IrScreen scr = IR_DONE;

// podmenu IR
static const char* menuItems[] = {"Nasluch", "Wyslij"};
static const int menuLen = 2;

// --- bufor etykiet dla listy zapisanych ---
// silnik menu chce tablice const char*, wiec budujemy ja dynamicznie
static char listLabels[IR_MAX][24];      // teksty pozycji
static const char* listPtrs[IR_MAX];     // wskazniki do nich
static int listMap[IR_MAX];              // listPtrs[k] -> ktory slot w bank
static int listCount = 0;

bool ir_isActive() { return scr != IR_DONE; }

void ir_init() {
  irrecv.enableIRIn();
  irsend.begin();
  loadBank();
}

// przebuduj liste zapisanych dla silnika menu
static void buildList() {
  listCount = 0;
  for (int i = 0; i < IR_MAX; i++) {
    if (!bank[i].used) continue;
    snprintf(listLabels[listCount], sizeof(listLabels[0]),
             "IR_%02d  0x%lX", i + 1, (unsigned long)bank[i].value);
    listPtrs[listCount] = listLabels[listCount];
    listMap[listCount] = i;
    listCount++;
  }
}

// --- wejscia w ekrany ---
static void enterMenu() {
  scr = IR_MENU;
  menu_begin("PODCZERWIEN", menuItems, menuLen);
  menu_setHint("klik:wybierz  L:wroc");
}

static void enterList() {
  buildList();
  scr = IR_LIST;
  if (listCount == 0) {
    // pusto - pokaz komunikat i wroc
    display_toast("Brak zapisanych", "Uzyj Nasluch");
    enterMenu();
    return;
  }
  menu_begin("WYSLIJ", listPtrs, listCount);
  menu_setHint("klik:wyslij L:wroc P:usun");
}

static void enterListen() {
  scr = IR_LISTEN;
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(0, 10, "NASLUCH IR");
    oled.drawHLine(0, 13, 128);
    oled.drawStr(0, 30, "Celuj pilotem");
    oled.drawStr(0, 44, "i nacisnij...");
    oled.setFont(u8g2_font_4x6_tr);
    oled.drawStr(0, 62, "L: powrot");
  } while (oled.nextPage());
}

void ir_open() {
  enterMenu();
}

// ====== GLOWNA OBSLUGA ======
void ir_run() {
  switch (scr) {

    // ---------- PODMENU IR ----------
    case IR_MENU: {
      MenuAction a = menu_update();
      if (a == MENU_BACK) { scr = IR_DONE; return; }   // wyjscie z modulu
      if (a == MENU_SELECT) {
        if (menu_selected() == 0) enterListen();
        else                      enterList();
      }
      break;
    }

    // ---------- NASLUCH ----------
    case IR_LISTEN: {
      if (input_getDir() == JOY_LEFT) { irrecv.resume(); enterMenu(); return; }

      if (irrecv.decode(&results)) {
        if (results.decode_type != UNKNOWN && results.bits >= 12) {
          int slot = freeSlot();
          if (slot < 0) {
            display_toast("Pamiec pelna!", "Usun cos");
          } else {
            bank[slot].value = results.value;
            bank[slot].bits = results.bits;
            bank[slot].protocol = results.decode_type;
            bank[slot].used = true;
            saveBank();
            char l2[20];
            snprintf(l2, sizeof(l2), "IR_%02d  0x%lX", slot + 1, (unsigned long)results.value);
            display_toast("Zapisano!", l2);
          }
          irrecv.resume();
          enterMenu();
          return;
        }
        irrecv.resume();
      }
      break;
    }

    // ---------- LISTA WYSLIJ ----------
    case IR_LIST: {
      MenuAction a = menu_update();
      int sel = menu_selected();            // pozycja w liscie (0..listCount-1)
      int slot = listMap[sel];              // realny slot w bank[]

      if (a == MENU_BACK) { enterMenu(); return; }

      if (a == MENU_SELECT) {               // klik = nadaj
        IRCode &c = bank[slot];
        display_toast("Wysylam...", "", 400);
        for (int r = 0; r < IR_REPEAT; r++) {
          irsend.sendNEC(c.value, c.bits);
          delay(40);
        }
        enterList();   // odswiez
      }

      if (a == MENU_RIGHT) {                // prawo = usun
        char q[24];
        snprintf(q, sizeof(q), "Usunac IR_%02d?", slot + 1);
        if (display_confirm(q)) {
          bank[slot].used = false;
          bank[slot].value = 0;
          saveBank();
          display_toast("Usunieto!");
        }
        enterList();   // przebuduj liste (moze byc pusto)
      }
      break;
    }

    default: break;
  }
}