#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "rf433_module.h"

// ======================================================
//  SUROWY CAPTURE 433 MHz
//  Odbiornik wypluwa ciag zmian stanu (HIGH/LOW). Mierzymy
//  dlugosc kazdego stanu w mikrosekundach = "odcisk" sygnalu.
//  Odtwarzanie = odegranie tych samych czasow na nadajniku.
// ======================================================

// ====== BUFOR PRZECHWYTYWANIA (wypelniany w przerwaniu) ======
static volatile uint16_t capBuf[RF433_MAX_EDGES];  // dlugosci kolejnych stanow [us]
static volatile int      capCount = 0;             // ile zbocz zlapano
static volatile uint32_t lastEdgeTime = 0;         // czas ostatniego zbocza
static volatile bool     capturing = false;        // czy aktualnie lapiemy

// minimalna/maksymalna sensowna dlugosc impulsu [us] - odfiltrowuje szum
#define PULSE_MIN  100
#define PULSE_MAX  10000
// dluga przerwa = koniec ramki [us]
#define GAP_END    8000
// minimalna sensowna liczba zbocz prawdziwego pilota
#define MIN_EDGES  16
// jesli ramka wypelnila prawie caly bufor = to szum, odrzuc
#define NOISE_LIMIT (RF433_MAX_EDGES - 8)

// ====== PRZERWANIE: wywolywane przy KAZDEJ zmianie stanu pinu RX ======
void IRAM_ATTR rf433_isr() {
  if (!capturing) return;
  uint32_t now = micros();
  uint32_t dur = now - lastEdgeTime;
  lastEdgeTime = now;

  // ignoruj zbyt krotkie (szum) - ale zapisuj reszte
  if (dur < PULSE_MIN) return;

  if (capCount < RF433_MAX_EDGES) {
    capBuf[capCount++] = (dur > PULSE_MAX) ? PULSE_MAX : dur;
  }
}

// ====== BANK ZAPISANYCH SYGNALOW (flash) ======
static Preferences prefs;

struct RFCode {
  uint16_t edges[RF433_MAX_EDGES];   // zapamietane czasy
  uint16_t count;                    // ile zbocz
  bool     used;
};
// uwaga: to duza struktura - trzymamy w RAM, zapis do NVS
static RFCode bank[RF433_MAX];

static void saveBank() {
  prefs.begin("rf433", false);
  prefs.putBytes("rfbank", bank, sizeof(bank));
  prefs.end();
}
static void loadBank() {
  prefs.begin("rf433", true);
  if (prefs.isKey("rfbank")) prefs.getBytes("rfbank", bank, sizeof(bank));
  prefs.end();
}
static int freeSlot() {
  for (int i = 0; i < RF433_MAX; i++) if (!bank[i].used) return i;
  return -1;
}
static int countSaved() {
  int n = 0;
  for (int i = 0; i < RF433_MAX; i++) if (bank[i].used) n++;
  return n;
}

// ====== STAN MODULU ======
enum RfScreen { RF_MENU, RF_LISTEN, RF_LIST, RF_DONE };
static RfScreen scr = RF_DONE;

static const char* menuItems[] = {"Nasluch", "Wyslij"};
static const int menuLen = 2;

static char listLabels[RF433_MAX][24];
static const char* listPtrs[RF433_MAX];
static int listMap[RF433_MAX];
static int listCount = 0;

bool rf433_isActive() { return scr != RF_DONE; }

// ====== INIT ======
void rf433_init() {
  pinMode(RF433_RX_PIN, INPUT);
  pinMode(RF433_TX_PIN, OUTPUT);
  digitalWrite(RF433_TX_PIN, LOW);
  attachInterrupt(digitalPinToInterrupt(RF433_RX_PIN), rf433_isr, CHANGE);
  loadBank();
}

// ====== budowanie listy dla silnika menu ======
static void buildList() {
  listCount = 0;
  for (int i = 0; i < RF433_MAX; i++) {
    if (!bank[i].used) continue;
    snprintf(listLabels[listCount], sizeof(listLabels[0]),
             "RF_%02d  (%d zb.)", i + 1, bank[i].count);
    listPtrs[listCount] = listLabels[listCount];
    listMap[listCount] = i;
    listCount++;
  }
}

// ====== wejscia w ekrany ======
static void enterMenu() {
  scr = RF_MENU;
  menu_begin("433 MHz", menuItems, menuLen);
  menu_setHint("klik:wybierz  L:wroc");
}

static void enterList() {
  buildList();
  if (listCount == 0) {
    display_toast("Brak zapisanych", "Uzyj Nasluch");
    enterMenu();
    return;
  }
  scr = RF_LIST;
  menu_begin("WYSLIJ 433", listPtrs, listCount);
  menu_setHint("klik:wyslij L:wroc P:usun");
}

static void drawListenScreen() {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(0, 10, "NASLUCH 433");
    oled.drawHLine(0, 13, 128);
    oled.drawStr(0, 30, "Nadaj sygnal");
    oled.drawStr(0, 44, "433 MHz...");
    oled.setFont(u8g2_font_4x6_tr);
    oled.drawStr(0, 62, "L: powrot");
  } while (oled.nextPage());
}

static void startCapture() {
  capCount = 0;
  lastEdgeTime = micros();
  capturing = true;
}

void rf433_open() {
  enterMenu();
}

// ====== NADAWANIE: odegraj zapamietane czasy na nadajniku ======
static void transmit(RFCode &c) {
  capturing = false;   // nie lap wlasnej transmisji
  for (int r = 0; r < RF433_REPEAT; r++) {
    bool level = HIGH;               // pierwszy stan zwykle HIGH
    for (int i = 0; i < c.count; i++) {
      digitalWrite(RF433_TX_PIN, level);
      delayMicroseconds(c.edges[i]);
      level = !level;                // przelacz stan
    }
    digitalWrite(RF433_TX_PIN, LOW);
    delay(20);                       // przerwa miedzy powtorzeniami
  }
}

// ====== GLOWNA OBSLUGA ======
void rf433_run() {
  switch (scr) {

    // ---------- PODMENU ----------
    case RF_MENU: {
      MenuAction a = menu_update();
      if (a == MENU_BACK) { scr = RF_DONE; return; }
      if (a == MENU_SELECT) {
        if (menu_selected() == 0) { scr = RF_LISTEN; drawListenScreen(); startCapture(); }
        else                      { enterList(); }
      }
      break;
    }

    // ---------- NASLUCH ----------
    case RF_LISTEN: {
      if (input_getDir() == JOY_LEFT) { capturing = false; enterMenu(); return; }

      // bufor sie zapelnil = ciagly szum, restartuj lapanie (nie zapisuj)
      if (capturing && capCount >= NOISE_LIMIT) {
        startCapture();   // zresetuj i lap dalej
        return;
      }

      // sprawdz czy ramka sie zakonczyla (dluga cisza po zboczach)
      if (capturing && capCount > MIN_EDGES) {
        uint32_t silence = micros() - lastEdgeTime;
        if (silence > GAP_END) {
          int n = capCount;
          capturing = false;

          // ramka za dluga (szum) - odrzuc i lap od nowa
          if (n >= NOISE_LIMIT) {
            startCapture();
            return;
          }

          // wyglada na prawdziwy sygnal - zapisz
          int slot = freeSlot();
          if (slot < 0) {
            display_toast("Pamiec pelna!", "Usun cos");
          } else {
            if (n > RF433_MAX_EDGES) n = RF433_MAX_EDGES;
            for (int i = 0; i < n; i++) bank[slot].edges[i] = capBuf[i];
            bank[slot].count = n;
            bank[slot].used = true;
            saveBank();
            char l2[20];
            snprintf(l2, sizeof(l2), "RF_%02d  %d zbocz", slot + 1, n);
            display_toast("Zlapano!", l2);
          }
          enterMenu();
          return;
        }
      }
      break;
    }

    // ---------- LISTA WYSLIJ ----------
    case RF_LIST: {
      MenuAction a = menu_update();
      int sel = menu_selected();
      int slot = listMap[sel];

      if (a == MENU_BACK) { enterMenu(); return; }

      if (a == MENU_SELECT) {
        display_toast("Wysylam...", "", 400);
        transmit(bank[slot]);
        enterList();
      }

      if (a == MENU_RIGHT) {
        char q[24];
        snprintf(q, sizeof(q), "Usunac RF_%02d?", slot + 1);
        if (display_confirm(q)) {
          bank[slot].used = false;
          bank[slot].count = 0;
          saveBank();
          display_toast("Usunieto!");
        }
        enterList();
      }
      break;
    }

    default: break;
  }
}
