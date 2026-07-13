#include <Arduino.h>
#include <Preferences.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include "config.h"
#include "display.h"
#include "input.h"
#include "menu.h"
#include "cc1101_hw.h"
#include "sg_capture.h"

// ======================================================
//  CAPTURE Sub-GHz - schemat jak IR:
//  Nasluch -> lapie raw sygnal -> zapis NVS jako SUB_xx
//  Wyslij  -> lista -> wybor -> nadaj (replay)
//  Bez analizy, prosto i na temat.
// ======================================================

#define CAP_MAX_EDGES 256
#define CAP_PULSE_MIN 80
#define CAP_PULSE_MAX 12000
#define CAP_GAP_END   8000
#define CAP_MIN_EDGES 16
#define CAP_NOISE_LIM (CAP_MAX_EDGES - 8)
#define SUB_MAX       10        // ile sygnalow pamietac

// ====== bufor capture (przerwanie) ======
static volatile uint16_t capBuf[CAP_MAX_EDGES];
static volatile int      capCount = 0;
static volatile uint32_t lastEdge = 0;
static volatile bool     capturing = false;

// ====== bank zapisanych (NVS) ======
static Preferences prefs;
struct SubCode {
  uint16_t edges[CAP_MAX_EDGES];
  uint16_t count;
  uint16_t freqX100;   // czestotliwosc * 100 (np. 43392) - zeby nadac na tej samej
  bool     used;
};
static SubCode bank[SUB_MAX];

static void saveBank() {
  prefs.begin("subghz", false);
  prefs.putBytes("subbank", bank, sizeof(bank));
  prefs.end();
}
static void loadBank() {
  prefs.begin("subghz", true);
  if (prefs.isKey("subbank")) prefs.getBytes("subbank", bank, sizeof(bank));
  prefs.end();
}
static int freeSlot() { for (int i=0;i<SUB_MAX;i++) if(!bank[i].used) return i; return -1; }
static int countSaved(){ int n=0; for(int i=0;i<SUB_MAX;i++) if(bank[i].used) n++; return n; }

// lista dla silnika menu
static char listLabels[SUB_MAX][24];
static const char* listPtrs[SUB_MAX];
static int listMap[SUB_MAX];
static int listCount = 0;

// musi byc wywolane raz przy starcie modulu
void sgcap_loadOnce() {
  static bool done = false;
  if (!done) { loadBank(); done = true; }
}

// ====== PRZERWANIE ======
void IRAM_ATTR sgcap_isr() {
  if (!capturing) return;
  uint32_t now = micros();
  uint32_t dur = now - lastEdge;
  lastEdge = now;
  if (dur < CAP_PULSE_MIN) return;
  if (capCount < CAP_MAX_EDGES)
    capBuf[capCount++] = (dur > CAP_PULSE_MAX) ? CAP_PULSE_MAX : dur;
}

static void startCap() {
  capCount = 0;
  lastEdge = micros();
  capturing = true;
}

// ====== NASLUCH ======
void capture_enterListen() {
  sgcap_loadOnce();
  cc_modeRawRX(CC_GDO0, sgcap_isr);
  startCap();
}

static void drawListen(int rssi) {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tr);
    char hdr[24];
    snprintf(hdr, sizeof(hdr), "NASLUCH %.2f", cc_getFreq());
    oled.drawStr(0, 10, hdr);
    oled.drawHLine(0, 13, 128);
    oled.setFont(u8g2_font_5x8_tr);
    oled.drawStr(0, 28, "Nacisnij pilot...");
    char r[24];
    snprintf(r, sizeof(r), "RSSI:%d  zb:%d", rssi, capCount);
    oled.drawStr(0, 42, r);
    oled.setFont(u8g2_font_4x6_tr);
    oled.drawStr(0, 62, "P:pasmo GD:stroj L:wroc");
  } while (oled.nextPage());
}

bool capture_runListen() {
  JoyDir d = input_getDir();

  if (d == JOY_LEFT) { capturing = false; cc_stopRawRX(CC_GDO0); return true; }
  if (d == JOY_RIGHT){ cc_nextBand(); cc_modeRawRX(CC_GDO0, sgcap_isr); startCap(); }
  if (d == JOY_UP)   { cc_tuneUp();   cc_modeRawRX(CC_GDO0, sgcap_isr); startCap(); }
  if (d == JOY_DOWN) { cc_tuneDown(); cc_modeRawRX(CC_GDO0, sgcap_isr); startCap(); }

  // szum zapelnil bufor - restart
  if (capturing && capCount >= CAP_NOISE_LIM) startCap();

  // koniec ramki?
  if (capturing && capCount > CAP_MIN_EDGES) {
    uint32_t silence = micros() - lastEdge;
    if (silence > CAP_GAP_END) {
      int n = capCount;
      capturing = false;
      if (n < CAP_NOISE_LIM) {
        int slot = freeSlot();
        if (slot < 0) {
          display_toast("Pamiec pelna!", "Usun cos");
        } else {
          for (int i=0;i<n;i++) bank[slot].edges[i] = capBuf[i];
          bank[slot].count = n;
          bank[slot].freqX100 = (uint16_t)(cc_getFreq()*100);
          bank[slot].used = true;
          saveBank();
          char l2[20];
          snprintf(l2, sizeof(l2), "SUB_%02d  %d zb.", slot+1, n);
          display_toast("Zapisano!", l2);
        }
        cc_stopRawRX(CC_GDO0);
        return true;   // wracamy do podmenu (jak IR)
      }
      startCap();   // szum, lap dalej
    }
  }

  int rssi = cc_getRSSI();
  drawListen(rssi);
  delay(40);
  return false;
}

// ====== WYSLIJ (lista + replay) ======
static void buildList() {
  listCount = 0;
  for (int i=0;i<SUB_MAX;i++){
    if(!bank[i].used) continue;
    snprintf(listLabels[listCount], sizeof(listLabels[0]),
             "SUB_%02d %.2f", i+1, bank[i].freqX100/100.0);
    listPtrs[listCount] = listLabels[listCount];
    listMap[listCount] = i;
    listCount++;
  }
}

void capture_enterList() {
  sgcap_loadOnce();
  buildList();
  menu_begin("WYSLIJ SUB", listPtrs, listCount);
  menu_setHint("klik:wyslij L:wroc P:usun");
}

// nadawanie: odegraj zapisane czasy na CC1101 w trybie TX
static void transmit(SubCode &c) {
  float f = c.freqX100 / 100.0;
  ELECHOUSE_cc1101.setMHZ(f);
  ELECHOUSE_cc1101.setCCMode(0);      // async/raw
  ELECHOUSE_cc1101.setModulation(2);  // ASK/OOK
  ELECHOUSE_cc1101.SetTx();

  pinMode(CC_GDO0, OUTPUT);
  for (int r=0; r<3; r++) {            // powtorz 3x
    bool level = HIGH;
    for (int i=0;i<c.count;i++){
      digitalWrite(CC_GDO0, level);
      delayMicroseconds(c.edges[i]);
      level = !level;
    }
    digitalWrite(CC_GDO0, LOW);
    delay(15);
  }
  // wroc do RX
  ELECHOUSE_cc1101.setCCMode(1);
  ELECHOUSE_cc1101.SetRx();
}

bool capture_runList() {
  if (listCount == 0) {
    // pusto - krotki komunikat i powrot
    display_toast("Brak zapisanych", "Uzyj Nasluch");
    return true;
  }

  MenuAction a = menu_update();
  int sel = menu_selected();
  int slot = listMap[sel];

  if (a == MENU_BACK) return true;

  if (a == MENU_SELECT) {
    display_toast("Wysylam...", "", 400);
    transmit(bank[slot]);
    capture_enterList();   // odswiez
  }

  if (a == MENU_RIGHT) {
    char q[24];
    snprintf(q, sizeof(q), "Usunac SUB_%02d?", slot+1);
    if (display_confirm(q)) {
      bank[slot].used = false;
      bank[slot].count = 0;
      saveBank();
      display_toast("Usunieto!");
    }
    buildList();
    if (listCount == 0) return true;
    capture_enterList();
  }
  return false;
}
