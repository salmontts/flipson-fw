#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "cc1101_hw.h"
#include "sg_scanner.h"
#include "sg_capture.h"
#include "subghz_module.h"

// ======================================================
//  SUB-GHZ ROUTER (cienki)
//  Podmenu: Nasluch / Wyslij / Skaner RSSI
//  Schemat jak IR - prosto i na temat.
// ======================================================

enum SgScreen { SG_MENU, SG_LISTEN, SG_LIST, SG_SCAN, SG_DONE };
static SgScreen scr = SG_DONE;

static const char* menuItems[] = {"Nasluch", "Wyslij", "Skaner RSSI"};
static const int menuLen = 3;

bool subghz_isActive() { return scr != SG_DONE; }

void subghz_init() {
  cc_init();
}

static void enterMenu() {
  scr = SG_MENU;
  menu_begin("SUB-GHZ", menuItems, menuLen);
  menu_setHint("klik:wybierz  L:wroc");
}

void subghz_open() {
  enterMenu();
}

void subghz_run() {
  switch (scr) {

    case SG_MENU: {
      MenuAction a = menu_update();
      if (a == MENU_BACK) { scr = SG_DONE; return; }
      if (a == MENU_SELECT) {
        int s = menu_selected();
        if (s == 0)      { scr = SG_LISTEN; capture_enterListen(); }
        else if (s == 1) { scr = SG_LIST;   capture_enterList(); }
        else             { scr = SG_SCAN;   scanner_enter(); }
      }
      break;
    }

    case SG_LISTEN: {
      if (capture_runListen()) enterMenu();
      break;
    }

    case SG_LIST: {
      if (capture_runList()) enterMenu();
      break;
    }

    case SG_SCAN: {
      if (scanner_run()) enterMenu();
      break;
    }

    default: break;
  }
}
