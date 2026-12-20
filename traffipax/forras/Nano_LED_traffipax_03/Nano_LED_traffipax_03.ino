// =============================================================================
// Nano_LED_traffipax_03 - 2026-12-20 (Claude Code): + FRISSITES-FOGADO (nano_friss_fogado.h, UJ TERV)
//   * indulaskor es 10 mp-enkent "NANO VER <n>" (a bootloader altal beirt verzio), 60 mp-enkent "NANO ID <uid>";
//   * az ESP "FRISS KERES <v>" kerdesere a Nano dont: ennek a tesztprogramnak nincs CAN-je es tempomatja,
//     ezert az indulas utan 10 mp-cel "FRISS MEHET" -> LED-ek ki -> szoftveresen a bootloaderbe (lelegzik),
//     az ESP atkuldi a csomagot. Az ESP_traffipax_17-tel mukodik (a 16-os ezt meg nem kerdezi).
//   * "FRISS VISSZA <v>" (visszaallas a korabbi csomagra, ha az uj nem fut rendesen): ugyanigy MEHET;
//   * indulaskor "NANO INDUL <n> <ok>" (ok = TAP / WDT / SW / RESET) - az ESP ebbol latja az ujraindulasokat;
//   * WATCHDOG (2 mp): ha a program lefagy, ujraindul (az ESP az A resz 500 ms-os ablakaban elkapja);
//   * a "NANO LED <n>" eletjel 2 mp-enkent marad (az ESP ebbol latja, hogy fut).
//   Ehhez a sketch mappajaban kell a nano_friss_fogado.h is.
// =============================================================================
// Nano_LED_traffipax_02 - a Nano R4 oldala az ESP_traffipax_08-hoz (R4 SMD alaplap 12)
// Keszult: 2026-12-17 (Claude, chat). Csak a traffipax-figyelmezteto proba, NEM a tempomat.
// UJ az 01-hez kepest: kisbetus szin = FOLYAMATOSAN vilagit (g / r / o), villogas nelkul.
//   Erre az ESP_traffipax_08 frissites utani "3 hosszu narancs" jelzesehez van szukseg
//   (az ESP maga idoziti a be/ki allapotot). A regi uzenetek (01) valtozatlanul mukodnek.
//
// Az ESP 200 ms-onkent kuldi (Serial1, D0/D1 <-> J3 <-> ESP GPIO20/21, 115200):
//   "L <szin> <ciklus_ms>"   szin: 0 = ki, G = zold, R = piros, O = narancs, F = nincs GPS-fix
//                                  g / r / o = folyamatosan zold / piros / narancs (ciklus mindegy)
// A Nano ennek megfeleloen villogtatja a R4 lap LED-jet:
//   D3 -> R27 470 ohm -> J1 A2 -> PIROS lab     D6 -> R12 470 ohm -> J1 B8 -> ZOLD lab
//   (kozos katod -> J1 A3 = GND)
// Biztonsag: ha 1 mp-ig nem jon uzenet az ESP-tol, a LED kialszik.
// Indulaskor 3x piros-zold-narancs teszt villanas (latod, hogy mindket szin jo).
// Eletjel az ESP fele 2 mp-enkent: "NANO LED <n>"
// =============================================================================
#include "nano_friss_fogado.h"
// VISSZAALLAS-PROBA: 1 = szandekosan HIBAS valtozat (indulas utan 5 mp-cel lefagy -> a watchdog ujrainditja,
// es ez ismetlodik). Ezt alairva, nagyobb verzioszammal kiadva az ESP_traffipax_17-nek vissza kell allnia
// az elozo, jol futo csomagra (3 piros, majd 3 zold). NORMAL KIADASHOZ: 0.
#define HIBAS_PROBA 0
const int PIN_HB    = A2;   // szivveres-kimenet: proba alatt alacsonyan tartjuk
const int PIN_PIROS = 3;
const int PIN_ZOLD  = 6;

char szin = '0';
int  ciklus = 1000;
unsigned long utolsoUzenet = 0, tElo = 0, n = 0;
String sor;

void ledek(bool piros, bool zold) { digitalWrite(PIN_PIROS, piros ? HIGH : LOW); digitalWrite(PIN_ZOLD, zold ? HIGH : LOW); }

void feldolgoz(const String& s) {
  // "L G 350"
  if (s.length() < 3 || s[0] != 'L' || s[1] != ' ') return;
  char c = s[2];
  if (c != '0' && c != 'G' && c != 'R' && c != 'O' && c != 'F' && c != 'g' && c != 'r' && c != 'o') return;
  int cik = s.length() > 4 ? s.substring(4).toInt() : 0;
  if (c == 'G' || c == 'R' || c == 'O') { if (cik < 80) cik = 80; if (cik > 3000) cik = 3000; }
  szin = c; ciklus = cik; utolsoUzenet = millis();
}

// --- frissites-fogado (nano_friss_fogado.h) ---
bool fTempomat() { return false; }                 // ebben a tesztprogramban nincs tempomat
int  fSebesseg() { return -1; }                    // es nincs CAN -> "nincs CAN-adat" ag
void fBiztonsag() { szin = '0'; ledek(false, false); digitalWrite(PIN_HB, LOW); }
void fKiir(const char* s) { Serial.println(s); }

void setup() {
  pinMode(PIN_HB, OUTPUT); digitalWrite(PIN_HB, LOW);
  pinMode(PIN_PIROS, OUTPUT); pinMode(PIN_ZOLD, OUTPUT); ledek(false, false);
  Serial.begin(115200);
  Serial1.begin(115200);
  for (int i = 0; i < 3; i++) {                    // indulasi teszt
    ledek(true, false); delay(200); ledek(false, true); delay(200); ledek(true, true); delay(200); ledek(false, false); delay(150);
  }
  Serial1.println("NANO LED INDULT");
  nffBegin(Serial1, fTempomat, fSebesseg, fBiztonsag, fKiir, 2000);   // "NANO INDUL/VER/ID" + watchdog 2 s
  Serial.print("Nano_LED_traffipax_03 indult (beirt verzio: "); Serial.print(nffVerzio());
  Serial.println(") - ESP uzenetre var (Serial1).");
}

void loop() {
  while (Serial1.available()) {
    char c = Serial1.read();
    if (c == '\n') { sor.trim(); if (!nffSor(sor)) feldolgoz(sor); sor = ""; }
    else if (c >= 32 && c < 127) { if (sor.length() < 60) sor += c; }
    else if (c != '\r') sor = "";                  // ESP indulasi szemet: eldobjuk
  }

  nffTick();
#if HIBAS_PROBA
  if (millis() > 5000) { Serial.println("HIBAS_PROBA: lefagyas (a watchdog 2 mp mulva ujraindit)"); while (1) {} }
#endif
  unsigned long m = millis();
  if (m - utolsoUzenet > 1000) szin = '0';         // nincs ESP-uzenet -> KI

  bool be = false;
  if (szin == 'F') be = (m % 3000) < 40;
  else if ((szin == 'G' || szin == 'R' || szin == 'O') && ciklus > 0) be = (m % ciklus) < (unsigned long)(ciklus / 2);
  switch (szin) {
    case 'g': ledek(false, true); break;           // folyamatos
    case 'r': ledek(true, false); break;
    case 'o': ledek(true, true); break;
    case 'G': ledek(false, be); break;
    case 'R': ledek(be, false); break;
    case 'O': case 'F': ledek(be, be); break;
    default:  ledek(false, false);
  }

  if (m - tElo >= 2000) {
    tElo = m; n++;
    Serial1.print("NANO LED "); Serial1.println(n);
    Serial.print("szin "); Serial.print(szin); Serial.print("  ciklus "); Serial.println(ciklus);
  }
}
