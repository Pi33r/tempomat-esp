// =============================================================================
// nano_frissito.h - a Nano R4 frissitese a GitHubrol, az ESP-n at (ESP_traffipax_13-tol)
// Claude (chat), 2026-12-18; 15-17: Claude Code, 2026-12-20.
//
// UJ A 22-BEN (chat 2026-12-24 07:25):
//   * "TB DFU": az A06-os bootloader DFU-modban (USB-n gep van) a varazsszora nem lep a B reszbe, hanem
//     "TB DFU"-t valaszol. Erre az ESP CSENDBEN marad: nincs lefagyas-proba, vesz-reset, frissites,
//     amig a Nano ujra NANO-sort nem kuld (legfeljebb 15 percig). (A 21-ig a lefagyas-proba varazsszava
//     a DFU-ban allo Nanot a B reszbe vitte -> az USB leallt -> a PC-n dfu-util: LIBUSB_ERROR_PIPE.)
//   * "nanodfu" parancs: dupla reset a diodan at (20 ms LOW, 200 ms szunet, 20 ms LOW) -> a Nano a
//     DFU-ba (lelegzes) lep; mozgast jelento Nanonal tilos. Utana ugyanaz a csend, mint fent.
//
// UJ A 21-BEN: a "FRISS KERES" 10 mp-enkent (Bence dontese, chat 2026-12-23 21:10). Mas nem valtozott.
//
// UJ A 20-BAN: a GitHub-hiba (verzio.txt / tempomat.tpfw) utan az .ino frissitesKezel()-je ujraprobal (5/10/20 mp),
//   HTTP-idotullepes 15 mp (GH_TIMEOUT).
//
// UJ A 19-BEN (chat 2026-12-20 23:24): a VISSZAALLASI PONT nem vesz el az ESP sajat frissitesekor
//   * az ELOZO (utolso jol futo) Nano-csomag a SPIFFS-teruletre kerul (Minimal SPIFFS: 128 KB, a program nem
//     hasznalja, az ESP-OTA nem irja); ha nem fer bele (> 128 KB), marad a regi hely (szabad OTA-terulet, 1 MB-tol);
//   * ha a tarolt ELOZO hianyzik / serult, a kovetkezo WiFi-s ellenorzeskor a GitHubrol potolja, a sorrend:
//       nano/<UID>/tempomat.tpfw, elozo.tpfw, v<n>.tpfw - azt fogadja el, amelyik fejlece PONTOSAN az
//       ESP altal jol futonak ismert verzio (NVS "nano/ev") es ehhez a Nanohoz (UID) valo; mast nem.
//     Igy a chat altal karbantartott elozo.tpfw is mukodik, de nem kotelezo (a jol futo verzio rendszerint
//     maga a tempomat.tpfw).
//
// UJ A 18-BAN (chat 2026-12-20 23:04: hamis "lefagyas" a GitHub-letoltes alatt):
//   * a Nano "nema" itelete (nanoNema) csak akkor igaz, ha (1) az ESP maga NEM volt blokkolva: egy 0,5 mp-nel
//     hosszabb loop-kor (WiFi / GitHub / letoltes / ESP-frissites / jelzes) utan 10 mp turelmi ido jar;
//     (2) a soros pufferben sincs bajt, es (3) az utolso BARMILYEN beerkezett bajt (nem csak a feldolgozott
//     "NANO" sor) is regebbi a hatarnal;
//   * VESZ-RESET elott: 3 mp CSENDES hallgatozas (varazsszo nelkul, a puffer urites nelkul) - ha barmi jon,
//     a Nano el; csak utana varazsszo-proba ("TB READY" = bootloaderben van), es csak ha az sem: VESZ-RESET.
//     (A 17-ben a varazsszo-proba eldobta a pufferben varakozo Nano-sorokat, es a futo program soha nem
//     valaszol TB READY-vel - igy egy mukodo Nanot is resetelhetett.)
//   * ugyanez az itelet szamit a frissites utani "elnemult" hibanal es a visszaallas vesz-lepesenel.
//
// UJ A 17-BEN - "UJ TERV" (Bence, 2026-12-20 22:10 / 22:17): A FRISSITESROL A NANO DONT, NEM AZ ESP.
//   1. A Nano-program (Nano_LED_traffipax_03-tol, nano_friss_fogado.h) jelenti magat:
//        "NANO INDUL <n> <ok>" indulaskor, "NANO VER <n>" 10 mp-enkent, "NANO ID <uid>" 60 mp-enkent.
//      NANO ID -> parositas ESP-reset NELKUL; NANO VER -> a Nanon tenylegesen futo verzio.
//   2. WiFi csak indulaskor (max. 5 perc): GitHub-ellenorzes, ha a Nanohoz ujabb van: letoltes -> FUGGO csomag
//      (NVS + az ESP szabad OTA-terulete; tapvesztest is tul el), aztan WiFi KI. (Ez a 16-oshoz kepest nem valtozott.)
//   3. Amig fuggo csomag van, 10 mp-enkent (21-tol; a 17-20-ban 30): "FRISS KERES <v>" a Nanonak. A Nano valaszol:
//        "FRISS MEHET"        -> a Nano maga all biztonsagos allapotba es SZOFTVERESEN a bootloaderbe ugrik;
//                                 az ESP reset NELKUL kuldi a varazsszot -> "TB READY" -> atkuldes (gyors zold)
//        "FRISS MOST NEM <ok>" -> kesobb ujra kerdez (ok: TEMPOMAT / MOZOG / VAR <mp>)
//        "FRISS NEM KELL <v>"  -> a Nanon mar ez vagy ujabb van -> a fuggo csomag torlodik
//      Ha a Nano NEM valaszol (regi program, pl. Nano_LED_traffipax_02): az ESP NEM nyul hozza (nincs reset),
//      a csomag fuggo marad (kezi dupla RESET -> lelegzik -> az ESP magatol kuld; vagy "nanok" parancs).
//   4. Ha a Nano magatol a bootloaderben van (kezi dupla RESET, megszakadt kuldes): "TB READY" a varazsszora
//      (3 mp-enkent probalja, ha van teendo) -> rogton kuld (reset nelkul).
//   5. Siker utan FIGYELES (22:17):
//        - 10 mp-en belul "NANO VER <uj>" (vagy "NANO INDUL <uj>") kell -> 3 hosszu ZOLD;
//        - utana 2 percig: ha a program legalabb ketszer ujraindul (watchdog; "NANO INDUL") vagy 8 mp-re elnemul,
//          az is HIBA;
//        - 2 perc stabil futas utan a csomag lesz az "UTOLSO JOL FUTO" (ELOZO) csomag (a visszaallashoz).
//      HIBA eseten - VISSZAALLAS (22:17: KOTELEZO): a hibas verziot megjegyzi (NVS "nano/rossz", automatikusan
//      nem probalja ujra, amig a GitHubon nem jon meg ujabb), 3 hosszu PIROS, es az ELOZO csomagot kuldi vissza:
//        a) "FRISS VISSZA <v>" a Nanonak (ha meg fut es ismeri: MEHET -> bootloader);
//        b) ha nem: 8 mp-ig surun kuldi a varazsszot (a watchdoggal ujrainduló Nano az A resz 500 ms-os
//           ablakaban elkaphato);
//        c) ha igy sem: VESZ-RESET a diodan at (ESP GPIO4 -> BAT54 -> Nano RST), es varazsszo;
//        d) ha igy sem: kiirja, hogy kezi dupla RESET kell (utana lelegzik -> az ESP magatol kuldi).
//      Sikeres visszaallas utan: 3 hosszu ZOLD (osszesen: 3 piros, majd 3 zold = hiba volt, visszaallt).
//   6. Lefagyas (22:10 b): ha a Nano (amely mar jelentett NANO VER-t) 5 mp-ig nema, es a varazsszora sem
//      jelentkezik a bootloader, VESZ-RESET a diodan at (indulasonkent legfeljebb 3, 1 percenkent egy).
//   A DIODAS RESET CSAK VESZHELYZETBEN: normal frissiteshez soha. A GPS-feltetel megszunt.
//   Kezi parancsok: "nanok" = a fuggo csomag atkuldese MOST (kezi felulbiralas, diodas resettel, ha a Nano
//   nem lelegzik; mozgast jelento Nanonal tilos); "nanov" = kezi visszaallas az ELOZO csomagra.
//
// TAROLAS (az ESP szabad OTA-teruleten, ~1,9 MB): 0-tol a FUGGO (uj) csomag, 1 MB-tol az ELOZO (jol futo).
//   Ha az ESP sajat maga frissul a GitHubrol, ez a terulet felulirodik: mindket tarolt Nano-csomag elvesz
//   (a CRC-ellenorzes ezt eszreveszi; a fuggot a kovetkezo WiFi-s ellenorzes ujra letolti).
//
// A Nano oldali parja: "Nano R4 sajat bootloader (Claude)" (B resz 07, a regebbi verziot is elfogadja -
// a visszaallashoz nem kell modositas), protokoll: tb/common/tb_proto.h; a Nano-program oldala:
// nano_friss_fogado.h (Nano_LED_traffipax_03).
// =============================================================================
#pragma once
#include <esp_ota_ops.h>
#include <esp_partition.h>
void wifiKi(const char* ok);   // az .ino-ban
void telNanoSor(const String& s);   // 25: telefon.h
extern bool apFut; void apBe(); void apKi(const char* ok); void telNanoFrissJelez(bool varhat);   // 26: telefon.h
void haromHosszu(char c);      // az .ino-ban: 'o' narancs, 'g' zold, 'r' piros

const char* GH_NANO_ALAP = "https://raw.githubusercontent.com/Pi33r/tempomat-esp/main/nano/";
const uint32_t TB_HDR = 192, TB_DARAB = 1024, TB_APP_MAX = 0x3A800 - 0x4000;   // 218 KB (B 07)
const uint32_t ELOZO_OFF = 0x100000;            // 17: az ELOZO csomag helye a szabad OTA-teruleten
const char TB_MAGIC_8[8] = { 0x1b, 'T', 'B', 'O', 'O', 'T', '!', '\n' };
const unsigned long KERDES_MS = 10000;          // 21: "FRISS KERES" ennyi idonkent (Bence: 30 helyett 10 mp)
const unsigned long FIGY_ELET_MS = 10000;       // 17: frissites utan ennyi ido alatt kell jelentkeznie
const unsigned long FIGY_STABIL_MS = 120000;    // 17: ennyi ideig figyeljuk az ujraindulast / elnemulast
const unsigned long FIGY_NEMA_MS = 8000;        // 17: ennyi csend = elnemult
const unsigned long LEFAGY_MS = 5000;           // 17: lefagyas-gyanu (csak NANO VER-t mar jelento Nanonal)
const unsigned long NANO_PROBA_SZUNET = 60000;  // sikertelen atkuldes utan
const int NANO_PROBA_MAX = 3;                   // indulasonkent

// 31: ALVERZIO A NANONAL IS (9.1). A csomag fejleceben es a bootloaderben csak egesz szam lehet: 9.1 = 901, 10 = 1000;
//   a 100 alatti szam a regi, egesz verzio (8 = 8.0). Az ESP-ben mindenutt a szazszoros szam van (800, 901, 1000),
//   kiirva mindig 8 / 9.1 / 10. FONTOS: a 9.1 utan a 10-es csomag fejleceben 1000 kell (nano_kiadas_2.sh intezi).
int nanoSzam(long n) { return n > 0 && n < 100 ? n * 100 : n; }
String nanoNev(int n) { return n < 0 ? String("-1") : verNev(n); }

String nanoUid = "";          // 32 hex, NVS-bol
int    nanoVer = 0;           // az utoljara sikeresen beirt / a Nano altal jelentett verzio
bool   nanoFrissKesz = false; // ebben a WiFi-ciklusban mar megnezte
int   nanoSeb = -1; unsigned long tNanoSeb = 0;     // "NANO SEB <km/h>" (csak tajekoztato + kezi parancsok vedelme)
bool  nanoBootban = false; unsigned long tBootban = 0, tBootProba = 0;   // a Nano magatol bootloaderben
// 17: a Nano-program jelentesei
bool  nanoUjProt = false;     // jelentett mar NANO VER / INDUL-t (ismeri a FRISS kerdest)
int   nanoProgVer = -1;       // a legutobb jelentett verzio (-1 = meg nem jelentett)
int   nanoIndulDb = 0;        // "NANO INDUL" sorok szama (figyeleskor nullazzuk)
uint32_t nanoSorDb = 0, figySorKezd = 0;   // minden "NANO ..." sor szamlaloja (eletjel a figyeleshez)
unsigned long tKerdes = 0; bool kerdesValasz = false; bool mehetJott = false; unsigned long tMehet = 0;
String utolsoNemOk = "";
// fuggo csomag (17: + eltolas a teruleten, + visszaallas-jelzo)
int   fuggoVer = 0; uint32_t fuggoMeret = 0, fuggoCrc = 0, fuggoCim = 0, fuggoOff = 0; bool fuggoVissza = false;
// 17: ELOZO (utolso jol futo) csomag
int   elozoVer = 0; uint32_t elozoMeret = 0, elozoCrc = 0, elozoCim = 0, elozoOff = ELOZO_OFF;   // 19: + eltolas
// 17: figyeles frissites utan
int   figyFazis = 0;          // 0 = nincs, 1 = eletjelre var (10 mp), 2 = stabilitas (2 perc)
int   figyVer = 0; bool figyVissza = false; unsigned long tFigy = 0;
uint32_t figyMeret = 0, figyCrc = 0, figyCim = 0;
bool  veszMod = false;        // 17: visszaallas folyamatban (b/c lepes engedelyezett)
int   nanoProba = 0, lefagyDb = 0; unsigned long tNanoProba = 0, tLefagy = 0;

void nanoBetolt() {
  pref.begin("nano", true);
  nanoUid = pref.getString("uid", ""); nanoVer = nanoSzam(pref.getInt("ver", 0));      // 31: a 30.6-ig 8, a 31-tol 800
  fuggoVer = nanoSzam(pref.getInt("fv", 0)); fuggoMeret = pref.getUInt("fm", 0); fuggoCrc = pref.getUInt("fc", 0); fuggoCim = pref.getUInt("fp", 0);
  fuggoOff = pref.getUInt("fo", 0); fuggoVissza = pref.getBool("fx", false);
  elozoVer = nanoSzam(pref.getInt("ev", 0)); elozoMeret = pref.getUInt("em", 0); elozoCrc = pref.getUInt("ec", 0); elozoCim = pref.getUInt("ep", 0);
  elozoOff = pref.getUInt("eo", ELOZO_OFF);                       // 19 (a 17-18 mindig ELOZO_OFF-ra tette)
  pref.end();
  veszMod = fuggoVissza;
}
void nanoMent() {
  pref.begin("nano", false); pref.putString("uid", nanoUid); pref.putInt("ver", nanoVer); pref.end();
}
void fuggoMent(int v, uint32_t m, uint32_t c, uint32_t cim, uint32_t off = 0, bool vissza = false) {
  fuggoVer = v; fuggoMeret = m; fuggoCrc = c; fuggoCim = cim; fuggoOff = off; fuggoVissza = v && vissza;
  pref.begin("nano", false);
  if (v) { pref.putInt("fv", v); pref.putUInt("fm", m); pref.putUInt("fc", c); pref.putUInt("fp", cim); pref.putUInt("fo", off); pref.putBool("fx", fuggoVissza); }
  else { pref.remove("fv"); pref.remove("fm"); pref.remove("fc"); pref.remove("fp"); pref.remove("fo"); pref.remove("fx"); }
  pref.end();
  tKerdes = 0; mehetJott = false; utolsoNemOk = "";
  if (!fuggoVissza) veszMod = false;
}
void elozoMent(int v, uint32_t m, uint32_t c, uint32_t cim, uint32_t off = ELOZO_OFF) {
  elozoVer = v; elozoMeret = m; elozoCrc = c; elozoCim = cim; elozoOff = off;
  pref.begin("nano", false);
  if (v) { pref.putInt("ev", v); pref.putUInt("em", m); pref.putUInt("ec", c); pref.putUInt("ep", cim); pref.putUInt("eo", off); }
  else { pref.remove("ev"); pref.remove("em"); pref.remove("ec"); pref.remove("ep"); pref.remove("eo"); }
  pref.end();
}
void nanoJelzoMent(const char* kulcs, int v) { pref.begin("nano", false); if (v) pref.putInt(kulcs, v); else pref.remove(kulcs); pref.end(); }

static uint32_t tbCrc32(const uint8_t* p, size_t n, uint32_t c = 0xFFFFFFFFu) {
  while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u))); }
  return c;
}
static void tbU32(uint8_t* p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

// a "TB READY ..." sor egy mezoje ("KEY", "APP", "VER", "ID"); "" ha nincs
static String tbMezo(const String& r, const char* nev) {
  String k = String(" ") + nev + " ";
  int i = r.indexOf(k); if (i < 0) return "";
  i += k.length(); int j = r.indexOf(' ', i);
  return j < 0 ? r.substring(i) : r.substring(i, j);
}

bool nanoJelentSeb() { return tNanoSeb && millis() - tNanoSeb < 30000; }
bool nanoMozog() { return nanoJelentSeb() && nanoSeb > 0; }
bool nanoEl(unsigned long ms = 5000) { return nanoUtolso && millis() - nanoUtolso < ms; }
// 22: a Nano USB-DFU-ban (laptop) -> csend, amig ujra nem jelentkezik (NANO-sor), legfeljebb DFU_CSEND_MS
const unsigned long DFU_CSEND_MS = 15UL * 60 * 1000;
unsigned long tDfuCsend = 0;
bool nanoDfuCsend() {
  if (!tDfuCsend) return false;
  if ((long) (nanoUtolso - tDfuCsend) > 0 || millis() - tDfuCsend > DFU_CSEND_MS) {
    Serial.println((long) (nanoUtolso - tDfuCsend) > 0 ? "Nano: ujra jelentkezett (DFU vege) -> a figyeles folytatodik."
                                                        : "Nano: 15 perce DFU-csend -> a figyeles folytatodik.");
    tDfuCsend = 0; return false;
  }
  return true;
}
void nanoDfuCsendKezd(const char* miert) {
  if (!tDfuCsend) Serial.printf("Nano: %s -> nem zavarom (nincs lefagyas-proba / reset / frissites), amig ujra nem jelentkezik (max. 15 perc).\n", miert);
  tDfuCsend = millis(); if (!tDfuCsend) tDfuCsend = 1;
}
// 18: blokkolas-figyeles es bajt-szintu eletjel
unsigned long tNanoBajt = 0, tTurelemIg = 0, tKorKezd = 0;
const unsigned long BLOKK_MS = 500, TUREL_MS = 10000;
void nanoBlokkVolt() { tTurelemIg = millis() + TUREL_MS; }
void nanoKorKezd() {                                   // a loop() elejen
  if (tKorKezd && millis() - tKorKezd > BLOKK_MS) nanoBlokkVolt();
  tKorKezd = millis();
}
// true = a Nano TENYLEG nema legalabb ms ota (lasd fent, 18)
bool nanoNema(unsigned long ms) {
  if (NANO.available()) return false;
  if (millis() - tKorKezd > BLOKK_MS) { nanoBlokkVolt(); return false; }   // ebben a korben az ESP blokkolt
  if ((long) (millis() - tTurelemIg) < 0) return false;
  unsigned long u = nanoUtolso; if (tNanoBajt && (!u || (long) (tNanoBajt - u) > 0)) u = tNanoBajt;
  return u && millis() - u >= ms;
}

// a Nano soraibol (loop): "NANO ..." es "FRISS ..." sorok
bool nanoKamGomb = false;
void nanoSorFeldolgoz(const String& s) {
  nanoBootban = false;                                               // fut a program -> nincs bootloaderben
  if (s.startsWith("NANO")) nanoSorDb++;
  if (s == "NANO KAM") { nanoKamGomb = true; return; }               // 36: hosszu CRUISE-nyomas (R4-Tempomat12); a loop() dolgozza fel
  if (s.startsWith("NANO SEB ")) { nanoSeb = s.substring(9).toInt(); tNanoSeb = millis(); return; }
  if (s.startsWith("NANO INDUL ") || s.startsWith("NANO VER ")) {
    bool indul = s.startsWith("NANO INDUL ");
    int v = nanoSzam(s.substring(indul ? 11 : 9).toInt());
    if (indul) { nanoIndulDb++; Serial.printf("Nano: %s\n", s.c_str()); }
    if (!nanoUjProt) Serial.printf("Nano: a program ismeri a FRISS kerdest (jelentett verzio: %s)\n", nanoNev(v).c_str());
    nanoUjProt = true; nanoProgVer = v;
    if (v > 0 && v != nanoVer && !figyFazis) { nanoVer = v; nanoMent(); }
    if (fuggoVer && !fuggoVissza && v >= fuggoVer && !figyFazis) {
      Serial.printf("Nano: mar a %s verzio fut -> a fuggo (%s) csomag nem kell.\n", nanoNev(v).c_str(), nanoNev(fuggoVer).c_str()); fuggoMent(0, 0, 0, 0);
    }
    return;
  }
  if (s.startsWith("NANO ID ")) {
    String id = s.substring(8); id.trim(); id.toUpperCase();
    if (id.length() == 32 && id != nanoUid) {
      Serial.printf("Nano: UJ PAROSITAS reset nelkul (NANO ID): %s\n", id.c_str());
      if (nanoUid.length()) { nanoVer = 0; fuggoMent(0, 0, 0, 0); elozoMent(0, 0, 0, 0); }   // masik Nano
      nanoUid = id; nanoMent();
    }
    return;
  }
  if (s.startsWith("FRISS MEHET")) { kerdesValasz = true; mehetJott = true; tMehet = millis(); Serial.println("Nano: FRISS MEHET -> a Nano a bootloaderbe ugrik"); return; }
  if (s.startsWith("FRISS MOST NEM")) {
    kerdesValasz = true;
    String ok = s.substring(14); ok.trim();
    if (ok != utolsoNemOk) { Serial.printf("Nano: most nem frissitheto (%s) - kesobb ujra kerdezem.\n", ok.c_str()); utolsoNemOk = ok; }
    return;
  }
  if (s.startsWith("FRISS NEM KELL")) {
    kerdesValasz = true;
    if (fuggoVer && !fuggoVissza) { Serial.printf("Nano: %s -> a fuggo csomag torolve.\n", s.c_str()); fuggoMent(0, 0, 0, 0); }
    return;
  }
}

static String tbBelep(uint32_t varMs = 3000, bool reset = true);
// 18: egy bajt a Nanotol (a loop es a lefagyas-proba is ezt hivja): sorokra bontas -> nanoSorFeldolgoz
void nanoBajtFeldolgoz(char c) {
  tNanoBajt = millis();
  if (c == '\n') { nanoSor.trim(); if (nanoSor.startsWith("NANO") || nanoSor.startsWith("FRISS")) { nanoUtolso = millis(); nanoSorFeldolgoz(nanoSor); }
    else if (nanoSor.startsWith("T ")) { nanoUtolso = millis(); nanoBootban = false; telNanoSor(nanoSor); }   // 25: telefon.h
    nanoSor = ""; }
  else if (nanoSor.length() < 250) nanoSor += c;                  // 25: 60 -> 250 (telemetria)
}
// ha van teendo es a Nano nem ad eletjelet: 3 mp-enkent varazsszo RESET NELKUL; "TB READY" = bootloaderben van
void nanoBootFigyel() {
  if (nanoDfuCsend()) return;                                    // 22
  if (otaFut || (!fuggoVer && nanoUid.length()) || figyFazis) return;
  if (!nanoNema(5000) || millis() - tBootProba < 3000) return;   // 18
  tBootProba = millis();
  String r = tbBelep(300, false);
  if (r.length()) {
    if (!nanoBootban) Serial.printf("Nano: a bootloaderben van (%s) -> kuldheto.\n", r.c_str());
    nanoBootban = true; tBootban = millis();
    String id = tbMezo(r, "ID"); id.toUpperCase();
    if (!nanoUid.length() && id.length() == 32) { nanoUid = id; nanoMent(); Serial.printf("Nano UID elmentve: %s\n", id.c_str()); }
  } else nanoBootban = false;
}

// egy sor a Nanotol (\n-ig), idotullepessel
static String tbSor(uint32_t ms) {
  String s; uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    while (NANO.available()) {
      char c = NANO.read();
      if (c == '\n') { s.trim(); return s; }
      if (c != '\r' && s.length() < 120) s += c;
    }
    delay(1);
  }
  return "";
}

// (reset: Nano RST a diodan at - CSAK VESZHELYZETBEN / kezi parancsra), majd a varazsszo 20 ms-onkent,
// amig a B resz jelentkezik. Reset nelkul ugyanez elkapja a magatol (pl. watchdoggal) ujrainduló Nanot is
// az A resz 500 ms-os ablakaban.
static String tbBelep(uint32_t varMs, bool reset) {
  while (NANO.available()) NANO.read();
  if (reset) {
    pinMode(PIN_NANO_RST, OUTPUT); digitalWrite(PIN_NANO_RST, LOW); delay(20);
    pinMode(PIN_NANO_RST, INPUT);                                 // elengedjuk (a dioda zar)
  }
  String buf; uint32_t t0 = millis();
  while (millis() - t0 < varMs) {
    NANO.write((const uint8_t*) TB_MAGIC_8, 8);
    uint32_t t1 = millis();
    while (millis() - t1 < 20) {
      while (NANO.available()) { char c = NANO.read(); if (buf.length() < 200) buf += c; else buf = buf.substring(100); }
      if (buf.indexOf("TB DFU") >= 0) {                               // 22: A06, USB-DFU-ban (laptop): beken hagyjuk
        nanoDfuCsendKezd("USB-DFU modban van (TB DFU)");
        delay(50); while (NANO.available()) NANO.read();
        return "";
      }
      int i = buf.indexOf("TB READY");
      if (i >= 0) {
        int j = buf.indexOf('\n', i);
        if (j > i) { String s = buf.substring(i, j); s.trim(); delay(50); while (NANO.available()) NANO.read(); return s; }
      }
      delay(1);
    }
  }
  return "";
}

// keretezett parancs: op + adat + crc32(adat), valasz: egy sor
static String tbParancs(char op, const uint8_t* adat, size_t n, uint32_t valaszMs) {
  while (NANO.available()) NANO.read();
  uint8_t crc[4]; tbU32(crc, ~tbCrc32(adat, n));
  NANO.write((uint8_t) op); if (n) NANO.write(adat, n); if (n) NANO.write(crc, 4);
  NANO.flush();
  return tbSor(valaszMs);
}

// "nanoid": kezi parositas diodas resettel (17-tol a NANO ID sor ezt reset nelkul elvegzi). true = sikerult
bool nanoParosit(bool reset = true) {
  Serial.println(reset ? "Nano: belepes a bootloaderbe (reset)..." : "Nano: parositas (a Nano mar a bootloaderben van)...");
  String r = tbBelep(3000, reset);
  if (!r.length()) {
    Serial.println("Nano: NEM jelentkezett. Van-e mar sajat bootloader a Nanon, es be van-e kotve a reset-vezetek (ESP GPIO4 -> dioda -> Nano RST)?");
    return false;
  }
  Serial.printf("Nano: %s\n", r.c_str());
  String id = tbMezo(r, "ID");
  if (id.length() == 32) {
    id.toUpperCase();
    if (id != nanoUid) { nanoUid = id; nanoVer = 0; fuggoMent(0, 0, 0, 0); elozoMent(0, 0, 0, 0); }
    String v = tbMezo(r, "VER");
    if (v.length()) nanoVer = nanoSzam(v.toInt());
    nanoMent();
    Serial.printf("Nano UID elmentve: %s  (GitHub-mappa: nano/%s/), beirt verzio: %s\n", nanoUid.c_str(), nanoUid.c_str(),
                  v.length() ? (v == "0" ? "ismeretlen (0)" : nanoNev(nanoVer).c_str()) : "? (regi B resz)");
  }
  if (tbMezo(r, "KEY") == "0") Serial.println("FIGYELEM: a Nanoban meg NINCS kulcs -> laptoprol: tempomat_fw_03.py kulcsbeiras (az ESP-n at).");
  Serial.printf("Nano ujrainditas: %s\n", tbParancs('R', nullptr, 0, 1000).c_str());
  return id.length() == 32;
}

// "atjaro": USB <-> Nano atlatszo hid (a laptopos tempomat_fw.py-nak). Az ESP tobbi resze all.
void nanoAtjaro(bool jelszoJott = false) {
  if (!jelszoJott) { Serial.println("ATJARO: Nano reset, utana minden bajt atmegy USB <-> Nano. Kilepes: ESP reset / USB kihuzasa."); Serial.flush(); delay(100); }
  szin = '0';
  pinMode(PIN_NANO_RST, OUTPUT); digitalWrite(PIN_NANO_RST, LOW); delay(20); pinMode(PIN_NANO_RST, INPUT);
  uint8_t b[256];
  for (;;) {
    int n = Serial.available(); if (n > 0) { n = Serial.readBytes(b, min(n, 256)); NANO.write(b, n); }
    n = NANO.available();       if (n > 0) { n = NANO.readBytes(b, min(n, 256)); Serial.write(b, n); }
    delay(0);
  }
}

static void sajatVillog(int ciklus) {
  bool be = (millis() % ciklus) < (unsigned long) (ciklus / 2);
  digitalWrite(PIN_LED, be ? HIGH : LOW); digitalWrite(PIN_LED_BE, be ? LOW : HIGH);
}

// 19: particio a kezdocime alapjan (program- VAGY adat-particio, pl. a SPIFFS-terulet)
static const esp_partition_t* particioCim(uint32_t cim) {
  const esp_partition_t* p = nullptr;
  esp_partition_type_t tipusok[2] = { ESP_PARTITION_TYPE_APP, ESP_PARTITION_TYPE_DATA };
  for (int t = 0; t < 2 && !p; t++) {
    esp_partition_iterator_t it = esp_partition_find(tipusok[t], ESP_PARTITION_SUBTYPE_ANY, NULL);
    for (; it; it = esp_partition_next(it)) { const esp_partition_t* q = esp_partition_get(it); if (q->address == cim) { p = q; break; } }
    if (it) esp_partition_iterator_release(it);
  }
  return p;
}
// 19: hova keruljon egy "meret" bajtos ELOZO csomag: a SPIFFS-teruletre (ha befer), kulonben a szabad OTA-teruletre
static const esp_partition_t* elozoCel(uint32_t meret, uint32_t& off) {
  const esp_partition_t* sp = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, NULL);
  if (sp && meret <= sp->size) { off = 0; return sp; }
  const esp_partition_t* p = esp_ota_get_next_update_partition(NULL);
  if (p && ELOZO_OFF + meret <= p->size) { off = ELOZO_OFF; return p; }
  return nullptr;
}

// a teruleten tarolt csomag ellenorzese (cim alapjan keresett particio, eltolas, meret, CRC)
static const esp_partition_t* csomagParticio(uint32_t cim, uint32_t off, uint32_t meret, uint32_t crc) {
  if (!meret) return nullptr;
  const esp_partition_t* p = particioCim(cim);
  if (!p || p == esp_ota_get_running_partition() || off + meret > p->size) return nullptr;
  static uint8_t b[1024]; uint32_t c = 0xFFFFFFFFu;
  for (uint32_t o = 0; o < meret; o += sizeof b) {
    uint32_t n = min((uint32_t) sizeof b, meret - o);
    esp_partition_read(p, off + o, b, n); c = tbCrc32(b, n, c);
  }
  return (~c == crc) ? p : nullptr;
}
static const esp_partition_t* fuggoParticio() { return fuggoVer ? csomagParticio(fuggoCim, fuggoOff, fuggoMeret, fuggoCrc) : nullptr; }
static const esp_partition_t* elozoParticio() { return elozoVer ? csomagParticio(elozoCim, elozoOff, elozoMeret, elozoCrc) : nullptr; }

// a tarolt csomag atkuldese a Nanonak
// 2 = a Nanon mar ez (vagy ujabb) van, 1 = siker, 0 = ujraprobalhato hiba, -1 = vegleges elutasitas
static int nanoAtkuld(const esp_partition_t* p, uint32_t off0, uint32_t meret, int ver, bool reset, bool vissza) {
  static uint8_t buf[TB_HDR > TB_DARAB + 6 ? TB_HDR : TB_DARAB + 6];
  String r = tbBelep(reset ? 3000 : 5000, reset);
  if (!r.length()) { Serial.println("Nano-frissites: a Nano bootloadere nem jelentkezett."); return 0; }
  Serial.printf("Nano: %s\n", r.c_str());
  if (tbMezo(r, "KEY") == "0") { Serial.println("Nano-frissites: a Nanoban nincs kulcs -> NEM kuldok semmit."); tbParancs('R', nullptr, 0, 1000); return -1; }
  String v = tbMezo(r, "VER");
  if (!vissza && v.length() && tbMezo(r, "APP") == "1" && nanoSzam(v.toInt()) >= ver) {   // mar fent van
    Serial.printf("Nano-frissites: a Nanon mar a %s verzio van -> nem kuldom at.\n", nanoNev(nanoSzam(v.toInt())).c_str());
    nanoVer = nanoSzam(v.toInt()); nanoMent();
    tbParancs('R', nullptr, 0, 1000);
    return 2;
  }

  esp_partition_read(p, off0, buf, TB_HDR);
  r = tbParancs('H', buf, TB_HDR, 60000);                         // alairas-ellenorzes + torles
  Serial.printf("Nano fejlec: %s\n", r.c_str());
  if (!r.startsWith("OK")) {                                      // torles ELOTT utasitotta el -> a regi program indul
    tbParancs('R', nullptr, 0, 1000);
    return (r.startsWith("ERR 1 ") || r.startsWith("ERR 14 ") || !r.length()) ? 0 : -1;
  }

  uint32_t adat = meret - TB_HDR, off = 0; int utolsoSzaz = -1;
  while (off < adat) {
    uint32_t n = min(TB_DARAB, adat - off);
    tbU32(buf, off); buf[4] = n & 0xFF; buf[5] = n >> 8;
    esp_partition_read(p, off0 + TB_HDR + off, buf + 6, n);
    bool jo = false;
    for (int prob = 0; prob < 3 && !jo; prob++) {
      r = tbParancs('D', buf, 6 + n, 5000);
      jo = r.startsWith("OK");
      if (!jo && !r.startsWith("ERR 1 ") && !r.startsWith("ERR 14 ")) break;   // csak atviteli hibat probalunk ujra
    }
    if (!jo) { Serial.printf("Nano-frissites HIBA a %u. bajtnal: %s\n", (unsigned) off, r.c_str()); return 0; }
    off += n;
    int sz = (int) (100ULL * off / adat);
    if (sz / 10 != utolsoSzaz / 10) { Serial.printf("  Nano: %d%%\n", sz); utolsoSzaz = sz; }
    sajatVillog(150);                                             // gyors zold villogas az ESP LED-jen
  }
  r = tbParancs('F', nullptr, 0, 10000);
  Serial.printf("Nano befejezes: %s\n", r.c_str());
  if (!r.startsWith("OK")) return 0;
  Serial.printf("Nano ujrainditas: %s\n", tbParancs('R', nullptr, 0, 1000).c_str());
  return 1;
}

// 17: az ELOZO csomag atmasolasa (a most bevalt csomag lesz a visszaallasi pont)
static bool elozoMasol(uint32_t cim, uint32_t meret, uint32_t crc, int ver) {
  const esp_partition_t* p = csomagParticio(cim, 0, meret, crc);
  uint32_t off = 0; const esp_partition_t* q = elozoCel(meret, off);   // 19: SPIFFS-terulet, ha befer
  if (!p || !q) return false;
  esp_partition_erase_range(q, off, (meret + 4095) & ~4095);
  static uint8_t b[1024];
  for (uint32_t o = 0; o < meret; o += sizeof b) {
    uint32_t n = min((uint32_t) sizeof b, meret - o);
    esp_partition_read(p, o, b, n); esp_partition_write(q, off + o, b, n);
  }
  elozoMent(ver, meret, crc, q->address, off);
  Serial.printf("Nano: visszaallasi pont (%s) mentve: %s.\n", nanoNev(ver).c_str(), off == 0 ? "SPIFFS-terulet (ESP-frissites nem irja felul)" : "szabad OTA-terulet (ESP-frissiteskor elveszhet)");
  if (!elozoParticio()) { elozoMent(0, 0, 0, 0); return false; }
  return true;
}

// 17: visszaallas inditasa (hiba utan automatikusan, vagy "nanov" paranccsal)
bool visszaallasIndit(const char* ok) {
  const esp_partition_t* p = elozoParticio();
  if (!p) { Serial.printf("Nano VISSZAALLAS (%s): NINCS tarolt elozo (jol futo) csomag -> kezi beavatkozas kell.\n", ok); return false; }
  Serial.printf("Nano VISSZAALLAS (%s): az elozo, jol futo %s csomag visszakuldese.\n", ok, nanoNev(elozoVer).c_str());
  fuggoMent(elozoVer, elozoMeret, elozoCrc, elozoCim, elozoOff, true);
  veszMod = true; nanoProba = 0; tNanoProba = 0;
  return true;
}

static void figyelesHiba(const char* ok) {
  figyFazis = 0;
  Serial.printf("Nano: az uj (%s) program HIBAS: %s\n", nanoNev(figyVer).c_str(), ok);
  haromHosszu('r');
  if (figyVissza) {                                                // a visszaallitott sem fut -> nincs tobb automatikus lepes
    Serial.println("Nano: a VISSZAALLITOTT program sem fut rendesen -> nem probalok tobbet (kezi beavatkozas kell).");
    fuggoMent(0, 0, 0, 0); veszMod = false;
    return;
  }
  pref.begin("nano", false); pref.putInt("rossz", figyVer); pref.end();   // automatikusan nem probaljuk ujra
  if (elozoVer == figyVer) elozoMent(0, 0, 0, 0);
  visszaallasIndit(ok);
}

// 17: frissites utani figyeles (loop-bol)
void nanoFigyel() {
  if (!figyFazis) return;
  unsigned long t = millis() - tFigy;
  if (figyFazis == 1) {
    bool el = figyVissza ? (nanoSorDb != figySorKezd)              // a visszaallitott lehet regi program: barmilyen eletjel
                         : (nanoProgVer == figyVer);
    if (el) {
      Serial.printf("Nano: az %s %s program fut -> 3 hosszu ZOLD; meg %lu mp-ig figyelem.\n",
                    figyVissza ? "VISSZAALLITOTT" : "uj", nanoNev(figyVer).c_str(), (FIGY_STABIL_MS - t) / 1000);
      haromHosszu('g'); nanoJelzoMent("uj", 0);
      figyFazis = 2; nanoUtolso = millis();
    } else if (t >= FIGY_ELET_MS) {
      figyelesHiba(nanoProgVer >= 0 ? "10 mp alatt nem az uj verziot jelentette" : "10 mp alatt nem jelentkezett (NANO VER)");
    }
    return;
  }
  // 2. fazis: stabilitas
  int ujraindul = nanoIndulDb - 1;
  if (ujraindul >= 2) { figyelesHiba("tobbszor ujraindult (watchdog?)"); return; }
  if (nanoNema(FIGY_NEMA_MS)) { figyelesHiba("elnemult"); return; }   // 18
  if (t >= FIGY_STABIL_MS) {
    figyFazis = 0;
    if (figyVissza) { veszMod = false; Serial.printf("Nano: a visszaallitott %s program stabil.\n", nanoNev(figyVer).c_str()); return; }
    Serial.printf("Nano: az uj %s program 2 perce stabil -> ez az uj visszaallasi pont.\n", nanoNev(figyVer).c_str());
    if (!elozoMasol(figyCim, figyMeret, figyCrc, figyVer)) Serial.println("Nano: az elozo-csomag mentese nem sikerult (pl. az ESP kozben frissult).");
  }
}

static void figyelesIndit(int ver, bool vissza, uint32_t m, uint32_t c, uint32_t cim) {
  figyFazis = 1; figyVer = ver; figyVissza = vissza; tFigy = millis();
  figyMeret = m; figyCrc = c; figyCim = cim;
  nanoProgVer = -1; nanoIndulDb = 0; figySorKezd = nanoSorDb;
  Serial.println("Nano: varok az uj program eletjelere (10 mp)...");
}

// a fuggo csomag atkuldese most. reset = diodas reset (csak kezi parancs / vesz-mod)
// 26: az atkuldes alatt a telefonos sajat halozat (es a webszerver-forgalom) KI; utana vissza, ha be volt kapcsolva.
//     Elotte az oldal kiirja, hogy a Nano frissul, es a kapcsolat 1-2 percre megszakad.
static bool fuggoKuldBelso(bool reset);
static bool fuggoKuld(bool reset) {
  bool ap = apFut && fuggoParticio();                            // ha nincs meg a csomag, nincs atkuldes sem
  // varni (hogy a telefon meg lassa az uzenetet) csak akkor szabad, ha a Nanot mi reseteljuk; ha mar a bootloaderben van
  // vagy MEHET-et kuldott, az idozites az ove, ilyenkor azonnal megy
  if (ap) { telNanoFrissJelez(reset); apKi("Nano-frissites, 1-2 perc"); }
  bool r = fuggoKuldBelso(reset);
  if (ap) apBe();                                                // sikeres es hibas atkuldes utan is
  return r;
}
static bool fuggoKuldBelso(bool reset) {
  tNanoProba = millis(); nanoProba++;
  const esp_partition_t* p = fuggoParticio();
  if (!p) {
    Serial.println("Nano: a tarolt csomag mar nincs meg / serult (pl. kozben az ESP frissult) -> a kovetkezo WiFi-s ellenorzeskor ujra letoltom.");
    fuggoMent(0, 0, 0, 0); return true;
  }
  if (wifiAktiv) wifiKi("Nano-frissites kovetkezik (a WiFi mar nem kell)");
  aktKamera = -1; szin = '0';
  Serial.printf("Nano-%s: a %s verzio atkuldese (%u bajt, kb. 30-60 mp, NE aramtalanitsd!)\n",
                fuggoVissza ? "VISSZAALLAS" : "frissites", nanoNev(fuggoVer).c_str(), (unsigned) fuggoMeret);
  int e = nanoAtkuld(p, fuggoOff, fuggoMeret, fuggoVer, reset, fuggoVissza);
  nanoBootban = false; mehetJott = false;
  digitalWrite(PIN_LED, LOW); digitalWrite(PIN_LED_BE, HIGH);
  if (e < 0) {
    if (!fuggoVissza) { pref.begin("nano", false); pref.putInt("rossz", fuggoVer); pref.end(); }
    Serial.printf("Nano-frissites: a Nano ELUTASITOTTA a %s csomagot. Nem probalom ujra.\n", nanoNev(fuggoVer).c_str());
    fuggoMent(0, 0, 0, 0); veszMod = false;
    nanoJelzoMent("hiba", 1); haromHosszu('r'); nanoJelzoMent("hiba", 0);
    return true;
  }
  if (e > 0) {
    int v = fuggoVer; bool vi = fuggoVissza; uint32_t m = fuggoMeret, c = fuggoCrc, cim = fuggoCim;
    if (e == 1) { nanoVer = v; nanoMent(); Serial.printf("Nano-%s KESZ: verzio %s.\n", vi ? "visszaallas" : "frissites", nanoNev(v).c_str()); }
    fuggoMent(0, 0, 0, 0); nanoProba = 0;
    if (e == 1) { nanoJelzoMent("uj", v); figyelesIndit(v, vi, m, c, cim); }
    return true;
  }
  Serial.printf("Nano-frissites: %d. proba sikertelen%s.\n", nanoProba,
                nanoProba < NANO_PROBA_MAX ? " (1 perc mulva ujra)" : " - ebben az indulasban nem probalom tobbet (a kovetkezo indulaskor igen)");
  nanoJelzoMent("hiba", 1); haromHosszu('r'); nanoJelzoMent("hiba", 0);
  return true;
}

// 17: a fuggo csomag kezelese (loop-bol, vagy "nanok" paranccsal). true = volt mit csinalni
bool nanoFuggoKezel(bool kezi) {
  if (!fuggoVer || !nanoUid.length()) { if (kezi) Serial.println("Nano: nincs fuggo csomag."); return false; }
  if (!kezi && nanoDfuCsend()) return false;                     // 22: USB-DFU alatt nem kuldunk
  if (otaFut || figyFazis) return false;
  bool bootban = nanoBootban && millis() - tBootban < 5000;
  if (kezi) {                                                      // "nanok": kezi felulbiralas
    if (nanoMozog() || aktKamera >= 0) { Serial.println("Nano: most NEM (a Nano mozgast jelent / kamerajelzes)."); return false; }
    return fuggoKuld(!bootban);
  }
  if (nanoProba >= NANO_PROBA_MAX) return false;
  if (tNanoProba && millis() - tNanoProba < NANO_PROBA_SZUNET && !mehetJott) return false;
  if (bootban) return fuggoKuld(false);                            // magatol / mar a bootloaderben: reset nelkul
  if (mehetJott) return fuggoKuld(false);                          // a Nano dontott: MEHET
  if (aktKamera >= 0) return false;
  // kerdes a Nanonak (csak ha el; ha nem valaszol: regi program -> nem nyulunk hozza, kiveve vesz-modban)
  if (nanoEl() && (!tKerdes || millis() - tKerdes >= KERDES_MS)) {
    static bool kiirta = false;
    if (tKerdes && !kerdesValasz && !veszMod && !kiirta && (kiirta = true)) Serial.println("Nano: nem valaszolt a FRISS KERES-re (regi program?) -> nem nyulok hozza; kezi dupla RESET-tel vagy 'nanok'-kal atkuldheto.");
    tKerdes = millis(); kerdesValasz = false;
    NANO.printf("%s %d%s\n", fuggoVissza ? "FRISS VISSZA" : "FRISS KERES", fuggoVer, telMozgF ? " M" : "");   // 32.1
    return false;
  }
  // VESZ-MOD (visszaallas): ha a Nano nem kerul a bootloaderbe kerdesre, elkapjuk / diodas reset
  if (veszMod && !mehetJott && millis() > 15000 && (nanoNema(5000) || (tKerdes && millis() - tKerdes >= 2000 && !kerdesValasz))) {
    tNanoProba = millis(); nanoProba++;
    Serial.println("Nano VISSZAALLAS: a varazsszo surun 8 mp-ig (a watchdoggal ujrainduló Nano elkapasa)...");
    String r = tbBelep(8000, false);
    if (!r.length()) {
      if (nanoDfuCsend()) { tKerdes = millis(); return true; }   // 22: "TB DFU" -> nincs reset
      Serial.println("Nano VISSZAALLAS: VESZ-RESET a diodan at...");
      r = tbBelep(3000, true);
    }
    if (r.length()) { nanoBootban = true; tBootban = millis(); nanoProba--; return fuggoKuld(false); }
    Serial.println("Nano VISSZAALLAS: a Nano nem kerult a bootloaderbe -> KEZI DUPLA RESET kell (utana magatol folytatom).");
    tKerdes = millis();
    return true;
  }
  return false;
}

// 17: lefagyas-figyeles: a NANO VER-t mar jelento Nano 5 mp-ig nema -> varazsszo-proba, ha az sem: VESZ-RESET
void nanoLefagyFigyel() {
  if (nanoDfuCsend()) return;                                    // 22
  if (otaFut || figyFazis || !nanoUjProt || !nanoUtolso || !nanoNema(LEFAGY_MS)) return;   // 18
  if (lefagyDb >= 3 || (tLefagy && millis() - tLefagy < 60000)) return;
  tLefagy = millis();
  // 18: 3 mp csendes hallgatozas (varazsszo nelkul); a beerkezo bajtokat rendesen feldolgozzuk
  uint32_t t0 = millis(); bool jott = false;
  while (millis() - t0 < 3000) { while (NANO.available()) { nanoBajtFeldolgoz(NANO.read()); jott = true; } if (jott) break; delay(5); }
  if (jott) { Serial.println("Nano: rovid csend volt, de el (nem fagyott le) -> nincs reset."); nanoBlokkVolt(); return; }
  String r = tbBelep(600, false);
  if (r.length()) { Serial.printf("Nano: nema, de a bootloaderben van (%s).\n", r.c_str()); nanoBootban = true; tBootban = millis(); return; }
  if (nanoDfuCsend()) return;                                    // 22: "TB DFU" jott -> nincs reset
  lefagyDb++;
  Serial.printf("Nano: %lu mp ota NEMA (lefagyas?) -> VESZ-RESET a diodan at (%d/3).\n", (millis() - nanoUtolso) / 1000, lefagyDb);
  pinMode(PIN_NANO_RST, OUTPUT); digitalWrite(PIN_NANO_RST, LOW); delay(20); pinMode(PIN_NANO_RST, INPUT);
}

// automatikus parositas: 17-tol a "NANO ID" sorbol (reset nelkul); ha a Nano a bootloaderben van, abbol
void nanoAutoParosit() {
  if (nanoUid.length() || !(nanoBootban && millis() - tBootban < 5000)) return;
  nanoParosit(false);
  nanoBootban = false;
}

// 19: a hianyzo / serult ELOZO csomag potlasa a GitHubrol. Csak azt fogadja el, amelyiknek a fejlece PONTOSAN
// az ESP altal jol futonak ismert verzio (elozoVer) es ehhez a Nanohoz valo. 1 = potolva, 0 = nem.
static int elozoLetolt(const String& url) {
  HTTPClient h; h.setTimeout(GH_TIMEOUT); h.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  WiFiClientSecure kl; kl.setInsecure();
  if (!h.begin(kl, url)) return 0;
  if (h.GET() != 200) { h.end(); return 0; }
  int32_t meret = h.getSize();
  if (meret <= (int32_t) TB_HDR || meret > (int32_t) (TB_HDR + TB_APP_MAX)) { h.end(); return 0; }
  WiFiClient* s = h.getStreamPtr(); static uint8_t b[1024]; uint8_t hdr[32]; int kh = 0; uint32_t t0 = millis();
  while (kh < 32 && millis() - t0 < 10000) { int n = s->available(); if (n > 0) kh += s->readBytes(hdr + kh, min(n, 32 - kh)); else delay(2); }
  if (kh < 32) { h.end(); return 0; }
  char uidHex[33]; for (int i = 0; i < 16; i++) sprintf(uidHex + 2 * i, "%02X", hdr[8 + i]);
  uint32_t ver = hdr[24] | hdr[25] << 8 | hdr[26] << 16 | (uint32_t) hdr[27] << 24;
  ver = nanoSzam(ver);                                           // 31: 8 -> 800, 901 marad
  if (memcmp(hdr, "TPFW", 4) || nanoUid != String(uidHex) || (int) ver != elozoVer) {
    Serial.printf("  %s: verzio %s - nem a keresett (%s).\n", url.substring(url.lastIndexOf('/') + 1).c_str(), nanoNev(ver).c_str(), nanoNev(elozoVer).c_str());
    h.end(); return 0;
  }
  uint32_t off = 0; const esp_partition_t* q = elozoCel(meret, off);
  if (!q) { h.end(); return 0; }
  esp_partition_erase_range(q, off, (meret + 4095) & ~4095);
  esp_partition_write(q, off, hdr, 32); uint32_t crc = tbCrc32(hdr, 32); int32_t kesz = 32; t0 = millis();
  while (kesz < meret && millis() - t0 < 15000) {
    int n = s->available();
    if (n > 0) { n = s->readBytes(b, min((int32_t) n, min((int32_t) sizeof(b), meret - kesz)));
                 esp_partition_write(q, off + kesz, b, n); crc = tbCrc32(b, n, crc); kesz += n; t0 = millis(); }
    else delay(2);
  }
  h.end();
  if (kesz != meret) return 0;
  elozoMent(elozoVer, (uint32_t) meret, ~crc, q->address, off);
  if (!elozoParticio()) { Serial.println("  a potolt csomag ellenorzese nem sikerult."); return 0; }
  Serial.printf("Nano: a visszaallasi pont (%s) potolva a GitHubrol (%s), helye: %s.\n", nanoNev(elozoVer).c_str(),
                url.substring(url.lastIndexOf('/') + 1).c_str(), off == 0 ? "SPIFFS-terulet" : "szabad OTA-terulet");
  return 1;
}
static void elozoPotol(const String& alap) {
  if (!elozoVer || elozoParticio()) return;
  Serial.printf("Nano: a visszaallasi pont (%s) hianyzik / serult -> potlas a GitHubrol...\n", nanoNev(elozoVer).c_str());
  const char* nevek[3] = { "tempomat.tpfw", "elozo.tpfw", nullptr };
  for (int i = 0; i < 3; i++) {
    String url = alap + (nevek[i] ? String(nevek[i]) : "v" + nanoNev(elozoVer) + ".tpfw");
    if (elozoLetolt(url)) return;
  }
  Serial.println("Nano: a visszaallasi pont NEM potolhato (a GitHubon nincs meg a jol futo verzio) - a kovetkezo sikeres frissites ujra letrehozza.");
}

// GitHub: van-e uj Nano-program ehhez a Nanohoz? Ha igen: letoltes -> FUGGO csomag (az atkuldes kulon lepes).
// Visszateres: true = megnezte (akar volt uj, akar nem), false = nem erte el.
bool nanoFrissites(bool kezi) {
  if (!nanoUid.length()) { if (kezi) Serial.println("Nano: nincs parositva (a Nano-program 'NANO ID' sora vagy 'nanoid' parancs)."); return true; }
  if (WiFi.status() != WL_CONNECTED) { if (kezi) Serial.println("Nano: nincs WiFi."); return false; }
  String alap = String(GH_NANO_ALAP) + nanoUid + "/";
  WiFiClientSecure kl; kl.setInsecure();
  HTTPClient h; h.setTimeout(GH_TIMEOUT); int uj = -1;   // 20: 15 mp
  if (h.begin(kl, alap + "verzio.txt")) {
    int kod = h.GET();
    if (kod == 200) uj = verSzam(h.getString());                    // 31: "9.1" is
    else if (kod == 404) { h.end(); if (kezi) Serial.println("Nano: a GitHubon nincs Nano-program ehhez az egyseghez."); return true; }
    h.end();
  }
  if (uj < 0) { Serial.println("Nano: a verzio.txt nem erheto el."); return false; }
  Serial.printf("Nano: beirt verzio %s, GitHubon %s%s\n", nanoNev(nanoVer).c_str(), nanoNev(uj).c_str(), fuggoVer ? (", fuggo: " + nanoNev(fuggoVer)).c_str() : "");
  elozoPotol(alap);                                              // 19: ha az ESP-frissites elvitte a visszaallasi pontot
  if (uj <= nanoVer) { Serial.println("Nano: nincs ujabb, nincs letoltes."); return true; }
  if (fuggoVissza) { Serial.println("Nano: visszaallas van folyamatban -> most nem toltok le ujat."); return true; }
  if (uj == fuggoVer && fuggoParticio()) { Serial.println("Nano: ez a verzio mar le van toltve (fuggo), csak az atkuldesre var."); return true; }
  pref.begin("nano", true); int rossz = nanoSzam(pref.getInt("rossz", 0)); pref.end();
  if (uj == rossz) { Serial.printf("Nano: a %s csomag mar egyszer HIBAS volt / a Nano elutasitotta - nem probalom ujra (csak ha ujabb jon).\n", nanoNev(uj).c_str()); return true; }

  // letoltes az ESP hasznalaton kivuli OTA-teruletere (0-tol; az ELOZO csomag 1 MB-tol marad)
  const esp_partition_t* p = esp_ota_get_next_update_partition(NULL);
  if (!p) { Serial.println("Nano: nincs szabad OTA-terulet."); return true; }
  HTTPClient h2; h2.setTimeout(GH_TIMEOUT); h2.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  WiFiClientSecure kl2; kl2.setInsecure();
  if (!h2.begin(kl2, alap + "tempomat.tpfw") || h2.GET() != 200) { Serial.println("Nano: a .tpfw nem toltheto le."); h2.end(); return false; }
  int32_t meret = h2.getSize();
  if (meret <= (int32_t) TB_HDR || meret > (int32_t) (TB_HDR + TB_APP_MAX) || (uint32_t) meret > ELOZO_OFF) {
    Serial.printf("Nano: hibas meret (%d).\n", (int) meret); h2.end(); return true;
  }
  fuggoMent(0, 0, 0, 0);                                         // a regi fuggo csomag (ha volt) itt felulirodik
  esp_partition_erase_range(p, 0, (meret + 4095) & ~4095);
  WiFiClient* s = h2.getStreamPtr(); static uint8_t b[1024]; int32_t kesz = 0; uint32_t tUtolso = millis(), crc = 0xFFFFFFFFu, tLed = 0;
  Serial.printf("Nano: letoltes (%d bajt)...\n", (int) meret);
  while (kesz < meret && millis() - tUtolso < 15000) {
    int n = s->available();
    if (n > 0) {
      n = s->readBytes(b, min((int32_t) n, min((int32_t) sizeof(b), meret - kesz)));
      esp_partition_write(p, kesz, b, n); crc = tbCrc32(b, n, crc); kesz += n; tUtolso = millis();
      sajatVillog(150);
      if (millis() - tLed >= 200) { tLed = millis(); NANO.println("L G 150"); }   // gyors ZOLD (a Nano meg fut)
    } else delay(2);
  }
  h2.end();
  NANO.println("L 0 0"); digitalWrite(PIN_LED, LOW); digitalWrite(PIN_LED_BE, HIGH);
  if (kesz != meret) { Serial.println("Nano: a letoltes megszakadt."); return false; }

  // gyors ellenorzes a fejlecbol (a valodi ellenorzest a Nano vegzi)
  uint8_t hdr[32]; esp_partition_read(p, 0, hdr, 32);
  char uidHex[33]; for (int i = 0; i < 16; i++) sprintf(uidHex + 2 * i, "%02X", hdr[8 + i]);
  uint32_t ver = hdr[24] | hdr[25] << 8 | hdr[26] << 16 | (uint32_t) hdr[27] << 24;
  ver = nanoSzam(ver);                                           // 31: 8 -> 800, 901 marad
  if (memcmp(hdr, "TPFW", 4) || nanoUid != String(uidHex) || (int) ver != uj) {
    Serial.printf("Nano: a csomag nem ehhez a Nanohoz / verziohoz valo (UID %s, verzio %s). NEM kuldom.\n", uidHex, nanoNev(ver).c_str());
    return true;
  }
  fuggoMent(uj, (uint32_t) meret, ~crc, p->address, 0, false);
  nanoProba = 0; tNanoProba = 0;
  Serial.printf("Nano: a %s csomag letoltve, FUGGO. Atkuldes (WiFi nelkul is), ha a Nano 'FRISS MEHET'-et valaszol "
                "(vagy a bootloaderben van).\n", nanoNev(uj).c_str());
  return true;
}

// indulaskor: ha a legutobbi jelzes elmaradt (pl. tapvesztes miatt)
void nanoIndulasiJelzes() {
  pref.begin("nano", false);
  int uj = pref.getInt("uj", 0), hiba = pref.getInt("hiba", 0);
  pref.remove("uj"); pref.remove("hiba"); pref.end();
  if (uj) Serial.printf("Nano-frissites (verzio %s) megtortent, de a figyeles nem fejezodott be (tapvesztes?).\n", nanoNev(nanoSzam(uj)).c_str());
  else if (hiba) { Serial.println("A legutobbi Nano-frissites sikertelen volt -> 3 hosszu PIROS"); haromHosszu('r'); }
  if (fuggoVer) Serial.printf("Nano: FUGGO csomag (verzio %s%s) - a Nano kerdezese 10 mp-enkent.\n", nanoNev(fuggoVer).c_str(), fuggoVissza ? ", VISSZAALLAS" : "");
  if (elozoVer) Serial.printf("Nano: tarolt visszaallasi pont: %s verzio%s.\n", nanoNev(elozoVer).c_str(), elozoParticio() ? "" : " (de mar nincs meg / serult)");
}

// 22: "nanodfu": dupla reset a diodan at -> a Nano a bootloader DFU-modjaba lep (lelegzes, USB-feltoltes).
// Az A resz a nem bekapcsolasi reset utan 500 ms-ig var a masodikra; 20 ms LOW, 200 ms szunet, 20 ms LOW.
void nanoDfu() {
  Serial.println("Nano: dupla reset a diodan at -> DFU (lelegzes)...");
  while (NANO.available()) NANO.read();
  pinMode(PIN_NANO_RST, OUTPUT); digitalWrite(PIN_NANO_RST, LOW); delay(20); pinMode(PIN_NANO_RST, INPUT);
  delay(200);
  pinMode(PIN_NANO_RST, OUTPUT); digitalWrite(PIN_NANO_RST, LOW); delay(20); pinMode(PIN_NANO_RST, INPUT);
  nanoBootban = false;
  nanoDfuCsendKezd("kezi DFU (nanodfu)");
  Serial.println("Nano: ha lelegzik, mehet a dfu-util / tempomat_fw_04.py usb. Kilepes: RESET a Nanon (vagy 15 perc).");
}
