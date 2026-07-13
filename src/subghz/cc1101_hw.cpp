#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include "config.h"
#include "cc1101_hw.h"

// ====== WSPOLNY STAN CZESTOTLIWOSCI ======
static const float bandPresets[] = {315.00, 433.92, 868.35, 915.00};
static const int   bandCount = 4;
static int   bandIdx = 1;            // start na 433.92 (brama!)
static float freq    = 433.92;
static const float fineStep = 0.05;  // krok dostrajania [MHz]

void cc_init() {
  ELECHOUSE_cc1101.setSpiPin(CC_SCK, CC_MISO, CC_MOSI, CC_CSN);
  ELECHOUSE_cc1101.setGDO(CC_GDO0, CC_GDO2);
  ELECHOUSE_cc1101.Init();
  ELECHOUSE_cc1101.setMHZ(freq);
  ELECHOUSE_cc1101.SetRx();
}

// --- czestotliwosc ---
void cc_nextBand() {
  bandIdx = (bandIdx + 1) % bandCount;
  freq = bandPresets[bandIdx];
  cc_applyFreq();
}
void cc_tuneUp() {
  freq += fineStep;
  if (freq > 928.0) freq = 928.0;
  cc_applyFreq();
}
void cc_tuneDown() {
  freq -= fineStep;
  if (freq < 300.0) freq = 300.0;
  cc_applyFreq();
}
float cc_getFreq() { return freq; }

void cc_applyFreq() {
  ELECHOUSE_cc1101.setMHZ(freq);
  ELECHOUSE_cc1101.SetRx();
}

// --- tryby ---
void cc_modeRSSI() {
  // standardowy odbior - wystarcza do pomiaru RSSI
  ELECHOUSE_cc1101.setCCMode(1);     // tryb pakietowy ok do RSSI
  ELECHOUSE_cc1101.setModulation(2); // ASK/OOK
  ELECHOUSE_cc1101.setMHZ(freq);
  ELECHOUSE_cc1101.SetRx();
}

void cc_modeRawRX(int gdo0Pin, void (*isr)()) {
  // tryb asynchroniczny: chip demoduluje i wystawia surowy sygnal na GDO0
  ELECHOUSE_cc1101.setCCMode(0);     // async / raw
  ELECHOUSE_cc1101.setModulation(2); // ASK/OOK (piloty, bramy)
  ELECHOUSE_cc1101.setMHZ(freq);
  ELECHOUSE_cc1101.SetRx();
  pinMode(gdo0Pin, INPUT);
  attachInterrupt(digitalPinToInterrupt(gdo0Pin), isr, CHANGE);
}

void cc_stopRawRX(int gdo0Pin) {
  detachInterrupt(digitalPinToInterrupt(gdo0Pin));
  ELECHOUSE_cc1101.setCCMode(1);     // wroc do trybu normalnego
}

// --- odczyt ---
int  cc_getRSSI()  { return ELECHOUSE_cc1101.getRssi(); }
bool cc_present()  { return ELECHOUSE_cc1101.getCC1101(); }
