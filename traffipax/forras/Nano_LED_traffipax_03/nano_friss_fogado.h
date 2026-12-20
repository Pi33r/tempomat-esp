// =============================================================================
// nano_friss_fogado.h - a Nano R4 programjanak "frissites-fogado" resze (Claude Code, 2026-12-20)
// Ugyanez a fajl kerul a Nano_LED_traffipax_03-ba es az R4-Tempomat3-ba (masold a sketch mappajaba).
//
// UJ TERV (Bence, 2026-12-20 22:10): a frissitesrol a NANO dont, nem az ESP.
//   ESP -> Nano:  "FRISS KERES <verzio>"   (amig az ESP-n fuggo csomag van, 30 mp-enkent)
//   Nano -> ESP:  "FRISS MEHET"            -> a Nano biztonsagos allapotba all (gaz = markolat),
//                                             majd SZOFTVERESEN a bootloaderbe ugrik (lelegzik)
//                 "FRISS MOST NEM <ok>"    -> az ESP kesobb ujra kerdez
//                                             ok: TEMPOMAT (be van kapcsolva) / MOZOG / VAR <mp>
//                 "FRISS NEM KELL <v>"     -> a Nanon mar ez vagy ujabb van
//   ESP -> Nano:  "FRISS VISSZA <verzio>"  (22:17) VISSZAALLAS a korabbi, jol futo csomagra: ugyanaz a dontes,
//                                             de NINCS verzio-ellenorzes (regebbi is mehet)
//   Eletjel / adatok (Nano -> ESP):
//                 "NANO INDUL <n> <ok>" indulaskor egyszer; ok = TAP / WDT / SW / RESET (az ujraindulas oka) -
//                                  ebbol latja az ESP, ha az uj program ujra meg ujra ujraindul (watchdog)
//                 "NANO VER <n>"   indulaskor es 10 mp-enkent; n = a bootloader altal beirt verzio
//                                  (0x3A800 verzio-rekord, CRC-vel ellenorizve; 0 = ismeretlen, pl. USB-rol feltoltve)
//                 "NANO ID <32 hex>" indulaskor es 60 mp-enkent (parositas ESP-reset nelkul)
//
// A FRISS MEHET feltetele: a tempomat NINCS bekapcsolva, ES
//   - a CAN-sebesseg legalabb 10 mp ota folyamatosan 0, VAGY
//   - legalabb 10 mp ota egyaltalan nincs CAN-sebesseg (pl. gyujtas ki / LED-tesztprogram).
//
// Ugras a bootloaderbe: az A resz (modositott Arduino DFU) "dupla RESET" jelzoje: VBTBKR[0] = 0x07738135,
// majd szoftveres reset. Az A ilyenkor egyenesen a lelegzo bootloader-modba megy (A valtoztatas nem kell),
// ott figyeli az ESP varazsszavat (D0/D1), a B resz "TB READY"-vel jelentkezik, az ESP kuld.
// A bootloaderben a Nano labai alaphelyzetben vannak: nincs szivveres -> a lap a kozvetlen markolatra kapcsol.
//
// WATCHDOG (22:17: KOTELEZO): az nffBegin() elinditja (alap: 2000 ms), az nffTick() frissiti -> az nffTick()-et
// a fociklus MINDEN koreben hivni kell. Ha a program lefagy, a watchdog ujrainditja; az A resz 500 ms-os ablakaban
// az ESP a varazsszoval elkapja (bootloader -> visszaallas). Ha a program sajat watchdogot hasznal (pl. tempomat,
// WDT.begin(500)), az nffBegin wdtMs = 0 parameterrel hivando, es a program frissiti a sajatjat.
// Az ujraindulas okat (RSTSR0/1) az nffBegin kiolvassa es TORLI - ha a programnak is kell, elotte olvassa ki.
//
// HASZNALAT (a sketchben):
//   #include "nano_friss_fogado.h"
//   bool fTempomat()   { return cruiseActive; }              // true = a tempomat be van kapcsolva
//   int  fSebesseg()   { return vanFrissSeb ? kmh : -1; }    // km/h, -1 = nincs CAN-adat
//   void fBiztonsag()  { ...tempomat ki, gaz = markolat... }  // MEHET elott hivodik (lehet nullptr)
//   void fKiir(const char* s) { ...kijelzore... }            // opcionalis (lehet nullptr)
//   setup():  Serial1.begin(115200); nffBegin(Serial1, fTempomat, fSebesseg, fBiztonsag, fKiir);
//   loop():   nffTick();   es minden beerkezo sorra (\n nelkul): if (!nffSor(sor)) sajatFeldolgoz(sor);
// =============================================================================
#pragma once
#include <Arduino.h>
#include <WDT.h>

#define NFF_INFO_ADDR   0x3A800u          // a B resz verzio-rekordja (tb_proto.h: TB_INFO_ADDR)
#define NFF_APP_START   0x4000u
#define NFF_APP_MAX     (NFF_INFO_ADDR - NFF_APP_START)
#define NFF_TAP_MAGIC   0x07738135u       // az A resz "dupla RESET" jelzoje (VBTBKR[0])

static HardwareSerial* nffSer = nullptr;
static bool (*nffTempomatCb)() = nullptr;
static int  (*nffSebCb)() = nullptr;
static void (*nffBiztCb)() = nullptr;
static void (*nffKiirCb)(const char*) = nullptr;
static uint32_t nffVer = 0;
static char nffUid[33];
static unsigned long nffTVer = 0, nffTId = 0, nffTNulla = 0, nffTNincs = 0;
static int nffElozoAll = -2;
static bool nffWdt = false;               // -1 = nincs CAN, 0 = all, 1 = mozog
const unsigned long NFF_NULLA_MS = 10000;  // ennyi ideig kell 0 km/h (vagy "nincs CAN")

static uint32_t nffCrc32(const uint8_t* p, uint32_t n) {
  static const uint32_t T[16] = { 0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4,
                                  0x4DB26158, 0x5005713C, 0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C,
                                  0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C };
  uint32_t c = 0xFFFFFFFFu;
  while (n--) { c ^= *p++; c = (c >> 4) ^ T[c & 15]; c = (c >> 4) ^ T[c & 15]; }
  return ~c;
}
static uint32_t nffRd32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }

// a bootloader altal beirt verzio (ugyanaz az ellenorzes, mint a B resz tb_app_version()-je); 0 = ismeretlen
uint32_t nffVerzioOlvas() {
  const uint8_t* r = (const uint8_t*) NFF_INFO_ADDR;
  if (memcmp(r, "TBVR", 4)) return 0;
  uint32_t ver = nffRd32(r + 4), size = nffRd32(r + 8), crc = nffRd32(r + 12);
  if (ver == 0xFFFFFFFFu || size < 8 || size > NFF_APP_MAX) return 0;
  if (nffCrc32((const uint8_t*) NFF_APP_START, size) != crc) return 0;   // pl. USB-rol feltoltott mas program
  return ver;
}
uint32_t nffVerzio() { return nffVer; }

static void nffKuldVer() { nffSer->print("NANO VER "); nffSer->println(nffVer); }
static void nffKuldId()  { nffSer->print("NANO ID ");  nffSer->println(nffUid); }

void nffBegin(HardwareSerial& s, bool (*tempomat)(), int (*seb)(), void (*bizt)(), void (*kiir)(const char*),
              uint32_t wdtMs = 2000) {
  const char* ok = (R_SYSTEM->RSTSR1_b.WDTRF || R_SYSTEM->RSTSR1_b.IWDTRF) ? "WDT" :
                   R_SYSTEM->RSTSR1_b.SWRF ? "SW" : R_SYSTEM->RSTSR0_b.PORF ? "TAP" : "RESET";
  R_SYSTEM->RSTSR1 = 0; R_SYSTEM->RSTSR0 = 0;
  nffSer = &s; nffTempomatCb = tempomat; nffSebCb = seb; nffBiztCb = bizt; nffKiirCb = kiir;
  nffVer = nffVerzioOlvas();                       // ~20-40 ms (CRC a programra); a watchdog inditasa ELOTT hivd
  const bsp_unique_id_t* u = R_BSP_UniqueIdGet();
  for (int i = 0; i < 16; i++) { static const char H[] = "0123456789ABCDEF";
    nffUid[2 * i] = H[u->unique_id_bytes[i] >> 4]; nffUid[2 * i + 1] = H[u->unique_id_bytes[i] & 15]; }
  nffUid[32] = 0;
  nffSer->print("NANO INDUL "); nffSer->print(nffVer); nffSer->print(" "); nffSer->println(ok);
  nffKuldVer(); nffKuldId();
  nffTVer = nffTId = millis();
  if (wdtMs) { nffWdt = WDT.begin(wdtMs); }
}

// a "biztonsagos-e most frissiteni" dontes; ok = ha nem, miert
static bool nffMehet(String& ok) {
  if (nffTempomatCb && nffTempomatCb()) { ok = "TEMPOMAT"; return false; }
  int v = nffSebCb ? nffSebCb() : -1;
  unsigned long kezd = v < 0 ? nffTNincs : (v == 0 ? nffTNulla : 0);
  if (v > 0) { ok = "MOZOG"; return false; }
  if (!kezd) { ok = "VAR 10"; return false; }                    // meg nem futott nffTick()
  unsigned long eltelt = millis() - kezd;
  if (eltelt < NFF_NULLA_MS) { ok = "VAR " + String((NFF_NULLA_MS - eltelt + 999) / 1000); return false; }
  return true;
}

// ugras a bootloaderbe (nem ter vissza)
[[noreturn]] void nffBootloaderbe() {
  nffSer->flush();
  delay(20);
  __disable_irq();
  R_SYSTEM->PRCR = (uint16_t) 0xA502;                              // PRC1 feloldas (VBTBKR)
  *((volatile uint32_t*) &R_SYSTEM->VBTBKR[0]) = NFF_TAP_MAGIC;
  R_SYSTEM->PRCR = (uint16_t) 0xA500;
  NVIC_SystemReset();
  while (1) {}
}

// a sorok feldolgozasa; true = a modul sora volt (FRISS ...)
bool nffSor(const String& s) {
  bool vissza = s.startsWith("FRISS VISSZA");
  if (!vissza && !s.startsWith("FRISS KERES")) return false;
  long kert = s.substring(vissza ? 12 : 11).toInt();
  if (!vissza && kert > 0 && nffVer && (uint32_t) kert <= nffVer) { nffSer->print("FRISS NEM KELL "); nffSer->println(nffVer); return true; }
  String ok;
  if (!nffMehet(ok)) { nffSer->print("FRISS MOST NEM "); nffSer->println(ok); return true; }
  if (nffBiztCb) nffBiztCb();                                     // gaz = markolat (mint tempomat KI)
  if (nffKiirCb) { char b[24]; snprintf(b, sizeof b, vissza ? "VISSZA v%ld" : "FRISSITES v%ld", kert); nffKiirCb(b); }
  nffSer->println("FRISS MEHET");
  nffBootloaderbe();
}

// minden loop-ban: allo-idozito + idoszakos jelentesek
void nffTick() {
  if (nffWdt) WDT.refresh();
  unsigned long m = millis();
  int v = nffSebCb ? nffSebCb() : -1;
  int all = v < 0 ? -1 : (v == 0 ? 0 : 1);
  if (all != nffElozoAll) {                                       // allapotvaltas: uj idozites
    nffElozoAll = all;
    nffTNulla = all == 0 ? (m | 1) : 0;
    nffTNincs = all == -1 ? (m | 1) : 0;
  }
  if (m - nffTVer >= 10000) { nffTVer = m; nffKuldVer(); }
  if (m - nffTId >= 60000)  { nffTId = m;  nffKuldId(); }
}
