#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "ir/ir_module.h"
#include "rf433/rf433_module.h"
#include "subghz/subghz_module.h"
// przyszle moduly:
// #include "nfc/nfc_module.h"

// menu glowne Flipsona
static const char* homeItems[] = {"Sub-GHz", "433 MHz", "Podczerwien", "NFC / RFID", "WiFi", "Ustawienia"};
static const int homeLen = sizeof(homeItems) / sizeof(homeItems[0]);

static void openHome() {
  menu_begin("== FLIPSON ==", homeItems, homeLen);
}

void setup() {
  Serial.begin(115200);
  input_init();
  display_init();
  ir_init();
  rf433_init();
  subghz_init();
  // nfc_init();
  openHome();
}

void loop() {
  // --- jesli modul aktywny, oddaj mu sterowanie ---
  if (ir_isActive())     { ir_run();     if(!ir_isActive())     openHome(); return; }
  if (rf433_isActive())  { rf433_run();  if(!rf433_isActive())  openHome(); return; }
  if (subghz_isActive()) { subghz_run(); if(!subghz_isActive()) openHome(); return; }

  // --- menu glowne na silniku ---
  MenuAction a = menu_update();
  if (a == MENU_SELECT) {
    switch (menu_selected()) {
      case 0: subghz_open(); break;        // Sub-GHz (CC1101)
      case 1: rf433_open(); break;         // 433 MHz
      case 2: ir_open(); break;            // Podczerwien
      // case 3: nfc_open();   break;
      default:
        display_toast("Wkrotce...", homeItems[menu_selected()]);
        openHome();
        break;
    }
  }
}
