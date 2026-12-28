// =============================================================================
// telefon.h - telefonos oldal az ESP SAJAT WiFi-halozatan (ESP_traffipax_25-tol)
// Claude (chat), 2026-12-24. Terv: otletlista G15 (KIEGESZITES 2026-12-24_4).
//
// HALOZAT: rejtett, WPA2, egyszerre 1 telefon. Cim: http://192.168.4.1
//   A nev es a jelszo az NVS-ben van ("tel"), NEM a (nyilvanos) programban. Elso inditaskor veletlen jelszo keszul;
//   USB soros monitoron: "ap" kiirja, "ap <nev>|<jelszo>" atirja, "ap be" / "ap ki" kapcsolja.
//   Be: indulaskor, es ha menet utan 10 mp-ig allunk. Ki: 5 perccel azutan, hogy nincs rajta telefon.
// OLDAL: oldal_html.h (gzip; forras: oldal/oldal.html). Kulon FreeRTOS-szalon fut (esp_http_server), ezert egy lassu
//   telefon NEM allitja meg a kamerajelzest. A loop() valtozoihoz ez a szal nem nyul: kesz szoveget (telJson) kap,
//   a parancsait pedig a loop() hajtja vegre (telLepes).
// VEDELEM: csak a sajat halozatrol valaszol (otthoni WiFi-rol / hotspotrol nem); a parancshoz sajat fejlec kell,
//   igy mas weboldal a telefonrol nem tud parancsot kuldeni.
//
// NANO-PROTOKOLL (az R4-es tempomatprogramnak; amig a Nano nem kuld "T " sort, az ESP semmi ujat nem kuld neki):
//   Nano -> ESP:  "T v87 r4210 g4 m1 tc0 w92 i31 c90 l1/120 e0 h0 a0 k6"   (kb. 5 / mp; a = hangolas menet kozben 0/1,
//                 s90 = ide all vissza a + gomb (RES), csak ha van, R4-Tempomat4-tol,
//                 a tobbi mint a BT-Tempomat7 puskaban) | "T L 0=10 1=2 ..." | "T NAPLO 6/87 ..." | "T DTC P0123 ..."
//                 "T TESZT ads1 mcp1 ts1 can1 vdd512 akku126 gaz0 fek0 kup0 qs0 gomb0"  (allo motornal, kb. 5 / mp)
//                   ads/mcp/ts/can: 1 = jo, 0 = hiba, 2 = meg nincs vizsgalva; vdd V x 100; akku V x 10; gaz %;
//                   gomb: 0 nincs, 1 CRUISE, 2 +, 3 -, 4 PAGE, 5 zarlat, 6 szakadas
//   ESP -> Nano:  "B L" lista | "B S<sor> <ertek>" | "B H1" / "B H0" hangolas be / ki | "B V" vissza az indulasi
//                 ertekekre | "B D" / "B C" DTC olvas / torol | "B N" naplo torles | "B R" gyari ertekek
//                 "B T1" onteszt (CSAK allo, nem jaro motornal: ADS, MCP, TS5A oda-vissza, A3-on visszamerve) | "B TL" LED-proba
//   A HATAROKAT ES A ZAROLAST A NANO IS KOTELES ELLENORIZNI, az ESP ellenorzese csak masodik vedelem.
// 26: Nano-csomag atkuldese alatt a sajat halozat KI ("nf" jelzes elotte); "mf" = a flashbe mentes tart (a letoltes
//     ilyenkor "foglalt"); kikapcsolt kamerajelzesnel figyelmezteto sav az oldal tetejen, indulaskor soros sor.
// 30 (2026-12-26):
//   * Az egyszeru beallitasok (tav, mkm, auto, rec, cam, ment) NEM vesznek el: kulon helyen varjak meg, hogy a loop() szabad
//     legyen; mindig a legutolso ertek ervenyes. A valasz "OK" = elmentve, "VAR" = sorban all (az oldal az a.json-bol latja a veget).
//   * Amig telefon van a sajat halozaton (es utana 10 mp-ig), az ESP magatol NEM internetezik (telFoglal). Kezzel indithato:
//     "friss" (frissites keresese), "kuldes" (ut kuldese most).
//   * /ossz.json: osszesito es traffipax-naplo. /szerviz: a szervizkonyv (GET / POST); a tartalmat az oldal kezeli, az ESP
//     csak tarolja (NVS "szerviz"), iras csak allva.
//   * a.json uj mezoi: mu = mit csinal eppen (1 frissitest keres, 2 letolt, 3 utat kuld, 4 Nano-csomagot keres), le = leallt a
//     motor / tartosan allunk, uv = az utolso mentett pont ideje, ment = automatikus mentes a telefonra, ku = kezi kuldes allapota.
// =============================================================================
#pragma once
#include <atomic>
#include <nvs.h>
#include <esp_http_server.h>
#include <lwip/sockets.h>
#include "oldal_html.h"
#include "ikon_png.h"
void wifiBe(unsigned long keziMs);                       // az .ino-ban

const unsigned long TEL_KI_MS = 5UL * 60 * 1000;         // ennyivel az utolso telefon utan kikapcsol
const unsigned long TEL_ALL_MS = 10000;                  // ennyi allas utan ujra bekapcsol (ha volt menet)
bool telAuto = true, telRec = true, telCam = true, telRejt = true, telMentes = true;
bool egysKi = false; static int egysX = -1;               // 34: ki van-e kapcsolva az egyseg / a Nano jelentese (-1: a program nem ismeri)
bool telMozgF = false;                                   // 32: frissites menet kozben is (alapbol KI)
String telNev, telJel;
bool apFut = false; int ghVer = 0, gpsSat = 0;
bool telKezi = false, telKuldMost = false; static int telKuldAll = 0;      // 30: kezzel inditott internetes munka; kuldes: 1 folyik, 2 kesz, 3 hiba
static unsigned long tApIg = 0, tApUjra = 0; static bool telVolt = false;
static httpd_handle_t telSrv = nullptr;
static SemaphoreHandle_t telZar = nullptr, telKesz = nullptr;
static char telJson[4400] = "{}";                        // telZar vedi
static char telCmd[240], telVal[100]; static volatile bool telCmdVan = false;
// a Nano telemetriaja
static String tT, tL, tN, tD, tX; static unsigned long tTe = 0;
static bool telNano() { return tTe && millis() - tTe < 3000; }
static bool telNf = false;                                // 26: a Nano-csomag atkuldese kovetkezik (az oldal kiirja)

int telSzam(const String& s, const char* kulcs) {        // " v87" -> 87 ; nincs: -1
  String k = String(" ") + kulcs; int i = -1;
  while ((i = s.indexOf(k, i + 1)) >= 0) { char c = s[i + k.length()]; if (c >= '0' && c <= '9') return s.substring(i + k.length()).toInt(); }
  return -1;
}
static bool telAll() {                                   // allunk? (a WiFi- es ESP-parancsokhoz)
  if (nanoMozog() || (telNano() && telSzam(tT, "v") > 0)) return false;
  return !(fix && millis() - utolsoFix < 3000) || sebKmh < 3.0f;
}
static String telTiszta(const String& s) { String k; for (size_t i = 0; i < s.length(); i++) { char c = s[i]; if (c >= ' ' && c < 127 && c != '"' && c != '\\') k += c; } return k; }
// 34: a Nano jelentese szerint ki / be. Kikapcsolaskor a RAM-ban levo ut meg elmentodik.
static void egysValt(bool ki) {
  if (ki) { menetMent("az egyseg kikapcsolva"); osszMent("az egyseg kikapcsolva"); aktKamera = -1; tX = ""; }
  egysKi = ki; pref.begin("tel", false); pref.putBool("ki", ki); pref.end();
  Serial.printf("Az egyseg %s.\n", ki ? "KIKAPCSOLVA" : "BEKAPCSOLVA");
}
// a Nano "T ..." sorai (nano_frissito.h: nanoBajtFeldolgoz)
void telNanoSor(const String& s) {
  String r = telTiszta(s.substring(1));                  // a szokoz az elejen marad
  if (r.startsWith(" L ")) tL = r.substring(3);
  else if (r.startsWith(" NAPLO")) { tN = r.substring(6); tN.trim(); }
  else if (r.startsWith(" DTC")) { tD = r.substring(4); tD.trim(); }
  else if (r.startsWith(" TESZT ")) tX = r.substring(6);  // a szokoz az elejen marad
  else if (r.length() > 2 && r[1] == 'v' && isdigit(r[2])) { tT = r; tTe = millis(); egysX = telSzam(tT, "x"); if ((egysX == 1) != egysKi) egysValt(egysX == 1); }
}

static void telMent() {
  pref.begin("tel", false); pref.putString("n", telNev); pref.putString("p", telJel); pref.putBool("h", telRejt);
  pref.putBool("auto", telAuto); pref.putBool("rec", telRec); pref.putBool("cam", telCam); pref.putInt("mkm", menetMinKm); pref.putInt("tav", menetTavM); pref.putBool("ment", telMentes); pref.putBool("smail", menetSajatLevel); pref.putBool("mozgf", telMozgF); pref.end();
}
static String telEsc(const String& s) {                  // JSON-szoveg (UTF-8 marad)
  String k; for (size_t i = 0; i < s.length(); i++) { uint8_t c = s[i]; if (c == '"' || c == '\\') { k += '\\'; k += (char)c; } else if (c >= 32) k += (char)c; }
  return k;
}

// ---------------- sajat halozat ----------------
void apBe() {
  tApIg = millis() + TEL_KI_MS;
  if (apFut) return;
  WiFi.mode(wifiAktiv ? WIFI_AP_STA : WIFI_AP);
  apFut = WiFi.softAP(telNev.c_str(), telJel.c_str(), 1, telRejt ? 1 : 0, 1);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  Serial.printf("Telefon: a sajat halozat %s (%s)\n", apFut ? "BEKAPCSOLVA" : "NEM INDULT EL", telNev.c_str());
}
void apKi(const char* ok) {
  if (!apFut) return;
  apFut = false; WiFi.softAPdisconnect(true); WiFi.mode(wifiAktiv ? WIFI_STA : WIFI_OFF);
  Serial.printf("Telefon: a sajat halozat KIKAPCSOLVA (%s)\n", ok);
}
int telDb() { return apFut ? WiFi.softAPgetStationNum() : 0; }
// 30: van-e rajtunk telefon (vagy 10 mp-nel nem regebben ment el)? Ilyenkor az ESP magatol nem internetezik: egyetlen radioja van.
bool telFoglal() {
  static unsigned long tVolt = 0; static bool volt = false;
  if (telDb() > 0) { tVolt = millis(); volt = true; } else if (volt && millis() - tVolt >= 10000) volt = false;
  return volt && !telKezi;
}
// 30: leallt-e a motor (Nano: fordulat 0), vagy menet utan 2 perce allunk (GPS). Indulas ota nem mentunk: igen.
static bool telLeall() {
  static bool ment = false; static unsigned long tMegy = 0;
  bool f = fix && !sim && millis() - utolsoFix < 3000;
  if ((f && sebKmh > 5) || nanoMozog()) { if ((f && sebKmh > 15) || nanoMozog()) ment = true; tMegy = millis(); }
  if (telNano()) return telSzam(tT, "r") == 0 && telSzam(tT, "v") <= 0;
  return !ment || millis() - tMegy > 120000;
}

// ---------------- 30: sorban allo egyszeru beallitasok ----------------
static const char* const TEL_SOR[] = { "auto", "rec", "cam", "ment", "mkm", "tav" };
static const int TEL_SOR_DB = 6;
static std::atomic<int> telVar[TEL_SOR_DB] = { {-1}, {-1}, {-1}, {-1}, {-1}, {-1} };
static int telSorHely(const char* c, int& ert) {          // "tav 30" -> 5, ert = 30; -1: nem ilyen parancs; -2: hibas ertek
  for (int i = 0; i < TEL_SOR_DB; i++) {
    int h = strlen(TEL_SOR[i]); if (strncmp(c, TEL_SOR[i], h) || c[h] != ' ') continue;
    int v = 0; if (sscanf(c + h + 1, "%d%n", &ert, &v) != 1 || c[h + 1 + v]) return -2;
    return ert < (i < 4 ? 0 : i == 4 ? 1 : 5) || ert > (i < 4 ? 1 : i == 4 ? 400 : 200) ? -2 : i;
  }
  return -1;
}

// ---------------- parancsok (a loop()-bol) ----------------
static esp_err_t telSkam(httpd_req_t* r) { String j = skJson(); httpd_resp_set_type(r, "application/json"); httpd_resp_set_hdr(r, "Cache-Control", "no-store"); return httpd_resp_send(r, j.c_str(), j.length()); }   // 36
static const char* telVegrehajt(String c) {              // nullptr = OK, kulonben a hiba szovege
  if (c.startsWith("mozgf ")) { telMozgF = c[6] == '1'; telMent(); return nullptr; }                // 32
  if (c.startsWith("ment ")) { telMentes = c[5] == '1'; telMent(); return nullptr; }                   // 30
  if (c == "sajat 0" || c == "sajat 1") { menetSajatLevel = c[6] == '1'; telMent(); return nullptr; }   // 38.1
  if (c.startsWith("auto ")) { telAuto = c[5] == '1'; telMent(); return nullptr; }
  if (c.startsWith("rec "))  { telRec = c[4] == '1'; if (!telRec) menetMent("rogzites KI"); telMent(); return nullptr; }
  if (c.startsWith("mkm ")) {                              // 27: legrovidebb ut (km)
    int v = c.substring(4).toInt(); if (v < 1 || v > 400) return "1 és 400 km között lehet.";
    menetMinKm = v; telMent(); return nullptr;
  }
  if (c.startsWith("tav ")) {                              // 29: pontok tavolsaga (m)
    int v = c.substring(4).toInt(); if (v < 5 || v > 200) return "5 és 200 méter között lehet.";
    menetTavM = v; telMent(); return nullptr;
  }
  if (c.startsWith("cam "))  { telCam = c[4] == '1'; if (!telCam) aktKamera = -1; telMent(); return nullptr; }
  if (egysKi && (c.startsWith("nano ") || c == "gyari")) return "Az egység ki van kapcsolva.";   // 34
  if (c.startsWith("nano ")) {
    if (!telNano()) return "A tempomatprogram nem válaszol.";
    String n = c.substring(5); bool jar = telSzam(tT, "v") != 0 || telSzam(tT, "r") != 0, hang = telSzam(tT, "a") > 0;
    int sor, ert, v = 0;
    if (sscanf(n.c_str(), "S%d %d%n", &sor, &ert, &v) == 2 && v == (int)n.length()) {
      if (sor < 0 || sor > 17 || ert < 0 || ert > 500) return "Hibás érték.";
      bool hangolo = (sor >= 6 && sor <= 8) || sor == 14 || sor == 15 || sor == 17;
      if (jar && !(hang && hangolo)) return "Ez csak álló, leállított motornál állítható.";
    } else if (n == "H0") {}
    else if (n == "V") { if (jar && !hang) return "Menet közben ez most zárva van."; }
    else if (n == "H1" || n == "D" || n == "C" || n == "N" || n == "T1" || n == "TL") { if (jar) return "Ez csak álló, leállított motornál megy."; }
    else return "Ismeretlen parancs.";
    NANO.println("B " + n); NANO.println("B L"); return nullptr;
  }
  // 36: traffipax felvetele es visszavonasa mozgas kozben is
  if (c == "kf") return skKoppint();
  if (c == "kv") return skVisszavon();
  if (!telAll() && !(c == "friss" && telMozgF))          // 35.1: bekapcsolt kapcsoloval mozgas kozben is
    return c == "friss" ? "Menet közben csak bekapcsolt „Frissítés menet közben” mellett megy." : "Ez csak álló motornál megy.";
  if (otaFut || figyFazis) return "Most frissítés fut, próbáld később.";
  if (c == "ki 1" || c == "ki 0") {                         // 34: az egyseg ki- / bekapcsolasa; a Nano ment, es ujraindul
    if (!telNano()) return "A tempomatprogram nem válaszol.";
    if (egysX < 0) return "Ehhez R4-Tempomat11 vagy újabb tempomatprogram kell.";
    if (telSzam(tT, "c") > 0 || tT.indexOf(" l0") < 0) return "Előbb kapcsold ki a tempomatot és a limitert.";
    NANO.println(c == "ki 1" ? "B X1" : "B X0"); return nullptr;
  }
  if (c == "km") {                                         // 37: a kulso memoriachip probaja
    { MenetZaro zar; kmProba(); if (menetKulso && kmEredm == KMP_NINCS) menetKulsoKi("a proba szerint nincs meg"); }
    if (!menetKulso && kmEredm == KMP_JO) { menetMent("a chip megjott"); menetIndul(); }          // 38: a kozben megjott chip azonnal hasznalatba kerul
    return nullptr;
  }
  if (c.startsWith("kt ")) { skUjraSzamoz(); return skTorol(c.substring(3).toInt()); }          // 36
  if (c.startsWith("kb ")) { skUjraSzamoz(); return skVissza(c.substring(3).toInt()); }
  if (c.startsWith("ks ")) {                               // 36: ks <id> <lat> <lon> <sugar> <hatar> <mod>
    unsigned long id; long la, lo; int su, ha, mo;
    if (sscanf(c.c_str(), "ks %lu %ld %ld %d %d %d", &id, &la, &lo, &su, &ha, &mo) != 6) return "Hibás kérés.";
    skUjraSzamoz(); return skAllit(id, la, lo, su, ha, mo);
  }
  if (c.startsWith("cim- ")) {                             // 29: cimzett torlese
    int i = c.substring(5).toInt(); if (i < 0 || i > 2 || c.length() > 7) return "Hibás sorszám.";
    menetCimek[i] = { "", false, 24, 500 }; menetCimMent(); return nullptr;
  }
  if (c.startsWith("cimbe ")) {                            // 29: cimzett BE / KI
    int i = -1, b = -1; if (sscanf(c.c_str(), "cimbe %d %d", &i, &b) != 2 || i < 0 || i > 2 || b < 0 || b > 1) return "Hibás kérés.";
    if (!menetCimJo(menetCimek[i].cim)) return "Ehhez a helyhez még nincs cím.";
    menetCimek[i].be = b; menetCimMent(); return nullptr;
  }
  if (c.startsWith("cim ")) {                              // 29: "cim <hely> <be> <jelzo> <meter>\n<cim>"
    int nl = c.indexOf('\n'); if (nl < 8) return "Hibás kérés.";
    int i = -1, b = -1, j = -1, m = -1; String a = c.substring(nl + 1); a.trim();
    if (sscanf(c.substring(0, nl).c_str(), "cim %d %d %d %d", &i, &b, &j, &m) != 4) return "Hibás kérés.";
    if (i < 0 || i > 2 || b < 0 || b > 1 || j < 0 || j > 31 || m < 50 || m > 5000) return "Hibás érték.";
    if (!menetCimJo(a)) return "Ez nem érvényes e-mail-cím (legfeljebb 64 karakter; csak angol betű, szám és . _ % + - lehet benne).";
    menetCimek[i] = { a, (bool)b, (uint8_t)j, m }; menetCimMent(); return nullptr;
  }
  if (c.startsWith("rejt ")) { telRejt = c[5] == '1'; telMent(); tApUjra = millis() + 1500; return nullptr; }
  if (c.startsWith("ap ")) {
    int s = c.indexOf('\n'); if (s < 4) return "Írd be a hálózat nevét.";
    String n = c.substring(3, s), p = c.substring(s + 1);
    if (n.length() > 32) return "Túl hosszú a név.";
    if (p.length() && (p.length() < 8 || p.length() > 63)) return "A jelszó 8-63 karakter legyen.";
    telNev = n; if (p.length()) telJel = p;
    telMent(); tApUjra = millis() + 1500; return nullptr;
  }
  if (c.startsWith("wifi+ ")) {
    int s = c.indexOf('\n'); if (s < 7) return "Írd be a hálózat nevét.";
    String n = c.substring(6, s), p = c.substring(s + 1);
    if (n.length() > 32 || p.length() > 63) return "Túl hosszú a név vagy a jelszó.";
    int h = -1; for (int i = 2; i >= 0; i--) if (!wNev[i].length()) h = i;
    for (int i = 0; i < 3; i++) if (wNev[i] == n) h = i;
    if (h < 0) return "Már három hálózat van mentve, előbb törölj egyet.";
    wifiMent(h, n, p); return nullptr;
  }
  if (c.startsWith("wifi- ")) { int i = c[6] - '0'; if (i < 0 || i > 2) return "Hibás sorszám."; wifiMent(i, "", ""); return nullptr; }
  if (c.startsWith("nul ")) {                              // 30: osszesito nullazasa
    int m = c == "nul a" ? 0 : c == "nul b" ? 1 : c == "nul ossz" ? 2 : c == "nul kam" ? 3 : -1; if (m < 0) return "Hibás kérés.";
    osszNullaz(m); return nullptr;
  }
  if (c == "friss" || c == "kuldes") {
    bool van = false; for (int i = 0; i < 3; i++) if (wNev[i].length()) van = true;
    if (!van) return "Nincs mentett hálózat. Adj hozzá egyet a Wi-Fi fülön.";
    if (c == "kuldes" && !menetGsId.length()) return "Még nincs beállítva, hova küldje.";
    if (telMunka) return "Most más internetes munka fut, próbáld később.";
    if (wifiAktiv && WiFi.status() == WL_CONNECTED) { wifiVolt = false; espGhKesz = kamListaKesz = nanoFrissKesz = githubKesz = false; frissProba = nanoGhProba = kamGhProba = 0; }
    else { if (wifiAktiv) wifiKi("ujrakezdes"); wifiBe(0); tWifiProba = millis() - 12000 + 5000; }   // 33: 5 mp mulva keres, addig a telefon bekapcsolja a hotspotot
    telKezi = true; telKuldMost = c == "kuldes"; telKuldAll = telKuldMost ? 1 : 0;                    // 30
    if (telKuldMost) espGhKesz = kamListaKesz = nanoFrissKesz = true;     // csak kuld, nem frissit
    else ghVer = 0;
    return nullptr;
  }
  if (c == "gyari") {
    if (telNano()) { if (telSzam(tT, "r") != 0) return "Ez csak leállított motornál megy."; NANO.println("B R"); NANO.println("B L"); }
    telAuto = telRec = telCam = telMentes = menetSajatLevel = true; telMozgF = false; menetMinKm = 1; menetTavM = 70; telMent(); return nullptr;     // a halozatok, a jelszo es a cimzettek szandekosan MARADNAK, az osszesito, a naplo es a szervizkonyv is
  }
  return "Ismeretlen parancs.";
}

// legkozelebbi kamera (legvonal, m) - egesz szamokkal keres, csak a gyoztesre szamol pontosan
static int telLegkozelebbi() {
  if (!fix) return -1;
  int32_t la = (int32_t)(lat * 1e6), lo = (int32_t)(lon * 1e6); int32_t ck = (int32_t)(cosf((float)rad(lat)) * 1024);
  int64_t b = INT64_MAX; int bi = -1;
  for (int i = 0; i < kamDb(); i++) {
    int64_t y = kam(i).lat - la, x = ((int64_t)(kam(i).lon - lo) * ck) >> 10, d = x * x + y * y;
    if (d < b && !kamKi(i)) { b = d; bi = i; }
  }
  return bi < 0 ? -1 : (int)tavolsag(lat, lon, kLat(bi), kLon(bi));
}
static void telJsonKesz() {
  static unsigned long tk = 0; static int lt = -1;
  if (!tk || millis() - tk > 2000) { tk = millis(); lt = telLegkozelebbi(); }
  bool f = fix && millis() - utolsoFix < 3000, st = wifiAktiv && WiFi.status() == WL_CONNECTED, nn = telNano();
  String j; j.reserve(1700); char b[460];
  snprintf(b, sizeof b, "{\"ver\":%d,\"up\":%lu,\"fix\":%d,\"sim\":%d,\"v\":%.1f,\"la\":%ld,\"lo\":%ld,\"sat\":%d,\"kt\":%d,\"kh\":%d,\"sz\":\"%c\",\"lt\":%d,"
           "\"cam\":%d,\"rec\":%d,\"auto\":%d,\"rejt\":%d,\"gs\":%d,\"mem\":%d,\"sta\":%d,\"gh\":%d,\"nv\":\"%s\",\"heap\":%lu,\"hz\":%d,\"nel\":%d,\"nf\":%d,",
           FW_SZAM, (unsigned long)(millis() / 1000), f, sim, f ? sebKmh : 0.0f, f ? lround(lat * 1e6) : 0L, f ? lround(lon * 1e6) : 0L, gpsSat,
           f && aktKamera >= 0 && !csend ? (int)aktTav : -1, aktKamera >= 0 ? kam(aktKamera).maxspeed : 0, szin, f ? lt : -1,
           telCam, telRec, telAuto, telRejt, menetGsId.length() > 0, menetTele(), !wifiAktiv ? 0 : st ? 2 : 1, ghVer, nanoNev(nanoProgVer).c_str(),   // 31: "9.1" szovegkent (9.10 != 9.1)
           (unsigned long)ESP.getFreeHeap(), rmcHz, nanoEl(), telNf);
  j += b; j += "\"ki\":" + String(nn ? egysX : egysKi ? 1 : -1) + ","; j += "\"mf2\":" + String((int)telMozgF) + ",\"ment\":" + String((int)telMentes) + ",\"le\":" + String((int)telLeall()) + ",\"uv\":" + String((unsigned long)menetUtoljara) + ",\"ku\":" + String(telKuldAll) + ",\"uz\":" + String((unsigned long)ossz.sUzem) + ",";   // 30
  j += "\"sk\":[" + String(skDb) + "," + String(skVer) + "," + String(skRDb) + ",\"" + (skMuv.mit && millis() - skMuv.t < 12000 ? String(skMuv.mit) : String("")) + "\"," + String(skMuv.sorsz) + "],";      // 36
  j += "\"kl\":[" + String(KAMERA_DB) + "," + String(klFej.jel ? 1 : 0) + "," + String(klFej.hibas) + ",\"" + (klFej.jel ? klFej.nev : KAMERA_FORRAS) + "\"],";   // 34
  snprintf(b, sizeof b, "\"nt\":%d,\"mk\":%ld,\"mc\":[%lu,\"%06lX\",%d,%d,%lu,%lu,%lu,%d,%d],", menetVanHely() ? 1 : 0, (long)tarDb() * 460, (unsigned long)(kmMeret >> 20), (unsigned long)kmId, kmEredm, kmHiba,
           (unsigned long)kmTorlMs, (unsigned long)kmIrMs, (unsigned long)kmOlvMs, menetKulso ? 1 : 0, (int)menetKulHiba); j += b;                      // 37: utak tarolasa el-e, kulso memoria
  j += "\"sl\":" + String((int)menetSajatLevel) + ",\"gv\":" + String(menetGsVer) + ",";      // 38.1
  j += "\"mkm\":" + String(menetMinKm) + ",\"tav\":" + String(menetTavM) + ",\"gt\":" + String(f && gpsIdo >= MENET_MIN_IDO ? (unsigned long)gpsIdo : 0UL) + ",\"cim\":[";
  for (int i = 0; i < 3; i++) { const MenetCim& c = menetCimek[i]; j += String(i ? "," : "") + "[\"" + telEsc(c.cim) + "\"," + String((int)c.be) + "," + String((int)c.jelzo) + "," + String(c.meter) + "]"; }
  j += "],";
  j += "\"ap\":\"" + telEsc(telNev) + "\",\"ssid\":\"" + (st ? telEsc(WiFi.SSID()) : String("")) + "\",\"w\":[";
  for (int i = 0; i < 3; i++) j += String(i ? "," : "") + "\"" + telEsc(wNev[i]) + "\"";
  j += "],\"t\":\"" + (nn ? tT : String("")) + "\",\"l\":\"" + (nn ? tL : String("")) + "\",\"x\":\"" + (nn ? tX : String("")) + "\",\"n\":\"" + tN + "\",\"d\":\"" + tD + "\"}";
  if (j.length() >= sizeof telJson - 28) return;            // 26: hely a "mf" mezonek (telAdat)
  xSemaphoreTake(telZar, portMAX_DELAY); memcpy(telJson, j.c_str(), j.length() + 1); xSemaphoreGive(telZar);
}

// ---------------- weboldal (kulon szal) ----------------
static bool telSajat(httpd_req_t* r) {                   // csak a sajat halozatrol erkezo keres
  struct sockaddr_storage a; socklen_t n = sizeof a; uint32_t ip = 0;
  if (getsockname(httpd_req_to_sockfd(r), (struct sockaddr*)&a, &n) != 0) return false;
  if (a.ss_family == AF_INET) ip = ((struct sockaddr_in*)&a)->sin_addr.s_addr;
#if LWIP_IPV6
  else if (a.ss_family == AF_INET6) memcpy(&ip, (uint8_t*)&((struct sockaddr_in6*)&a)->sin6_addr + 12, 4);
#endif
  char h[40] = "";
  if (ip == (uint32_t)IPAddress(192, 168, 4, 1) && httpd_req_get_hdr_value_str(r, "Host", h, sizeof h) == ESP_OK && !strcmp(h, "192.168.4.1")) return true;
  httpd_resp_set_status(r, "403 Forbidden"); httpd_resp_sendstr(r, "Csak a tempomat sajat halozatarol: http://192.168.4.1"); return false;
}
static esp_err_t telFo(httpd_req_t* r) {
  if (!telSajat(r)) return ESP_OK;
  httpd_resp_set_type(r, "text/html; charset=utf-8"); httpd_resp_set_hdr(r, "Content-Encoding", "gzip"); httpd_resp_set_hdr(r, "Cache-Control", "no-cache");
  return httpd_resp_send(r, (const char*)OLDAL_GZ, OLDAL_HOSSZ);
}
static esp_err_t telIkon(httpd_req_t* r) {                // 27: ikon a telefon fokepernyojere
  if (!telSajat(r)) return ESP_OK;
  httpd_resp_set_type(r, "image/png"); httpd_resp_set_hdr(r, "Cache-Control", "max-age=86400");
  return httpd_resp_send(r, (const char*)IKON_PNG, IKON_HOSSZ);
}
static esp_err_t telAdat(httpd_req_t* r) {
  if (!telSajat(r)) return ESP_OK;
  static char b[sizeof telJson];                         // a szerver egy szalon fut
  xSemaphoreTake(telZar, portMAX_DELAY); strcpy(b, telJson); xSemaphoreGive(telZar);
  size_t n = strlen(b);                                  // 26: a mentes allapota elo (a loop() mentes kozben nem frissit)
  if (n && b[n - 1] == '}') snprintf(b + n - 1, sizeof b - n + 1, ",\"mf\":%d,\"mu\":%d}", menetMentFut ? 1 : 0, (int)telMunka);
  httpd_resp_set_type(r, "application/json; charset=utf-8"); httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_sendstr(r, b);
}
static esp_err_t telParancs(httpd_req_t* r) {
  if (!telSajat(r)) return ESP_OK;
  char h[4] = ""; httpd_resp_set_type(r, "text/plain; charset=utf-8");
  if (httpd_req_get_hdr_value_str(r, "X-Tempomat", h, sizeof h) != ESP_OK || r->content_len < 1 || r->content_len >= sizeof telCmd) { httpd_resp_set_status(r, "400 Bad Request"); return httpd_resp_sendstr(r, "ERR Hibás kérés."); }
  static char b[sizeof telCmd]; int n = 0;
  while (n < (int)r->content_len) { int k = httpd_req_recv(r, b + n, r->content_len - n); if (k <= 0) return ESP_FAIL; n += k; }
  b[n] = 0;
  int ert = 0, hely = telSorHely(b, ert);                  // 30: egyszeru beallitas -> sorba all, nem vesz el
  if (hely == -2) return httpd_resp_sendstr(r, "ERR Hibás érték.");
  if (hely >= 0) {
    telVar[hely] = ert;
    for (int i = 0; i < 100 && telVar[hely] >= 0; i++) vTaskDelay(pdMS_TO_TICKS(20));                  // legfeljebb 2 mp
    return httpd_resp_sendstr(r, telVar[hely] < 0 ? "OK" : "VAR");
  }
  if (telCmdVan) return httpd_resp_sendstr(r, "ERR A tempomat most foglalt, próbáld újra.");
  xSemaphoreTake(telKesz, 0); memcpy(telCmd, b, n + 1); telCmdVan = true;
  if (xSemaphoreTake(telKesz, pdMS_TO_TICKS(3000)) != pdTRUE) {      // a loop() epp letolt / kuld
    if (telCmdVan) { telCmdVan = false; return httpd_resp_sendstr(r, "ERR A tempomat most foglalt, próbáld újra."); }
    if (xSemaphoreTake(telKesz, pdMS_TO_TICKS(3000)) != pdTRUE) return httpd_resp_sendstr(r, "ERR Nem jött válasz, nézd meg, sikerült-e.");
  }
  return httpd_resp_sendstr(r, telVal);
}
// a mai ut: tz = perc (a telefon idozonaja); csv: ido,lat,lon,km/h
struct TelKi { httpd_req_t* r; char b[1200]; int n; bool jo; };
static void telIr(TelKi& k, const char* s) {
  int h = strlen(s);
  if (k.n + h > (int)sizeof k.b) { if (k.jo) k.jo = httpd_resp_send_chunk(k.r, k.b, k.n) == ESP_OK; k.n = 0; }
  memcpy(k.b + k.n, s, h); k.n += h;
}
struct TelOlvasJel { TelOlvasJel() { menetOlvasKezd = millis(); menetOlvasFut = true; } ~TelOlvasJel() { menetOlvasFut = false; } };
static esp_err_t telUt(httpd_req_t* r) {
  if (!telSajat(r)) return ESP_OK;
  if (menetMentFut) { httpd_resp_set_status(r, "503 Service Unavailable"); return httpd_resp_sendstr(r, "ERR foglalt"); }   // 26: az oldal ujraprobalja
  TelOlvasJel jel;                                       // 26: amig ez tart, a nem surgos mentes var
  bool gpx = strncmp(r->uri, "/ut.gpx", 7) == 0; char q[96] = "", e[12] = "0", s[200], t[24], qe[14] = "", qu[14] = "";
  if (httpd_req_get_url_query_str(r, q, sizeof q) == ESP_OK) { httpd_query_key_value(q, "tz", e, sizeof e); httpd_query_key_value(q, "e", qe, sizeof qe); httpd_query_key_value(q, "u", qu, sizeof qu); }
  long tz = constrain(atol(e), -840L, 840L) * 60;
  uint32_t ee = (uint32_t)strtoul(qe, nullptr, 10), uu = (uint32_t)strtoul(qu, nullptr, 10); bool tart = ee && uu && uu >= ee;   // 29: egy konkret ut (korabbi utak)
  // 38: az utak listajabol: melyik ut(ak) kellenek, es hol kezdodnek (27: csak a hatarnal hosszabbak)
  std::vector<MenetUt> jok; float uKm = 0; bool uJo = true; uint32_t veg = uu;
  bool ok = menetUtak([&](const MenetUt& x, bool) {
    if (tart) { if (x.e == ee || (x.e <= ee && x.u >= ee)) jok.assign(1, x); return true; }
    uKm = x.km; uJo = menetUtJo(x); if (!uJo) return true;
    uint32_t n = (x.u + tz) / 86400; size_t k = 0; for (auto& y : jok) if ((y.u + tz) / 86400 >= n) jok[k++] = y;   // csak az utolso nap utjai
    jok.resize(k); jok.push_back(x); veg = x.u; return true;
  });
  if (!ok) { httpd_resp_set_status(r, "503 Service Unavailable"); return httpd_resp_sendstr(r, "ERR"); }
  uint32_t nap = (veg + tz) / 86400;
  if (!tart) { static char ut[24]; snprintf(ut, sizeof ut, "%.1f,%d", uKm, uJo); httpd_resp_set_hdr(r, "X-Ut", ut); }   // a legutobbi ut hossza, eleri-e a hatart
  auto benne = [&](uint32_t t) { for (size_t i = 0; i < jok.size(); i++) if (t >= jok[i].e && (t <= jok[i].u || (!tart && uJo && i + 1 == jok.size()))) return true; return false; };
  TelKi* k = (TelKi*)malloc(sizeof(TelKi)); if (!k) return httpd_resp_send_500(r);
  k->r = r; k->n = 0; k->jo = true;
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  if (gpx) {
    menetIdoSzoveg((tart ? ee : veg) + tz, t, sizeof t); t[10] = 0; snprintf(q, sizeof q, "%s", t);
    snprintf(e, sizeof e, "%s", q); static char cd[60]; snprintf(cd, sizeof cd, "attachment; filename=\"ut-%s.gpx\"", e);
    httpd_resp_set_type(r, "application/gpx+xml"); httpd_resp_set_hdr(r, "Content-Disposition", cd);
    telIr(*k, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<gpx version=\"1.1\" creator=\"Tempomat-ESP\" xmlns=\"http://www.topografix.com/GPX/1/1\">\n");
  } else httpd_resp_set_type(r, "text/csv");
  uint32_t u = 0; bool nyitva = false;
  if (!jok.empty()) menetOlvas([&](const MenetPont& p, uint32_t so, int he) {
    if (tart && (so > jok[0].vSo && so != 0xFFFFFFFFUL) && p.ido > uu) return false;     // 38: az ut vege utan nem olvas tovabb
    if (tart ? (p.ido < ee || p.ido > uu) : ((p.ido + tz) / 86400 != nap || !benne(p.ido))) return k->jo;
    if (!gpx) { snprintf(s, sizeof s, "%lu,%ld,%ld,%u,%d\n", (unsigned long)p.ido, (long)p.la, (long)p.lo, (unsigned)p.seb, (int)p.mag); telIr(*k, s); return k->jo; }
    menetIdoSzoveg(p.ido, t, sizeof t);
    if (!u || p.ido < u || p.ido - u > MENET_SZUNET_S) { if (nyitva) telIr(*k, "</trkseg></trk>\n"); snprintf(s, sizeof s, "<trk><name>%s</name><trkseg>\n", t); telIr(*k, s); nyitva = true; }
    snprintf(s, sizeof s, "<trkpt lat=\"%.6f\" lon=\"%.6f\"><ele>%d</ele><time>%s</time><desc>%u km/h</desc></trkpt>\n", p.la / 1e6, p.lo / 1e6, p.mag, t, (unsigned)p.seb);
    telIr(*k, s); u = p.ido; return k->jo;
  }, jok[0].kSo, jok[0].kHe - 1);
  if (gpx) { if (nyitva) telIr(*k, "</trkseg></trk>\n"); telIr(*k, "</gpx>\n"); }
  if (k->jo && k->n) k->jo = httpd_resp_send_chunk(r, k->b, k->n) == ESP_OK;
  bool jo = k->jo; free(k);
  return jo && httpd_resp_send_chunk(r, nullptr, 0) == ESP_OK ? ESP_OK : ESP_FAIL;
}
// 29: a korabbi utak listaja (legregebbi elol): [kezdet, vege, km x10, menetido mp, legnagyobb km/h, emelkedes, ereszkedes, min mag, max mag, eleje hianyzik]
static esp_err_t telUtak(httpd_req_t* r) {
  if (!telSajat(r)) return ESP_OK;
  if (menetMentFut) { httpd_resp_set_status(r, "503 Service Unavailable"); return httpd_resp_sendstr(r, "ERR foglalt"); }
  TelOlvasJel jel;
  // 38: alapbol a legujabb 80 ut es a honapok osszesitve; h=<ev*12+ho-1>: egy honap; tol=<ido>: ami azota vegzodott (a telefonra menteshez),
  //     a legregebbitol, legfeljebb 80, es m = ennyi maradt ki
  char q[96] = "", e[12] = "0", qh[12] = "0", qt[14] = "0";
  if (httpd_req_get_url_query_str(r, q, sizeof q) == ESP_OK) { httpd_query_key_value(q, "tz", e, sizeof e); httpd_query_key_value(q, "h", qh, sizeof qh); httpd_query_key_value(q, "tol", qt, sizeof qt); }
  long tz = constrain(atol(e), -840L, 840L) * 60; int kh = atoi(qh), marad = 0; uint32_t tol = strtoul(qt, nullptr, 10);
  struct Ho { int h, db; float km; }; std::vector<Ho> hok; std::vector<MenetUt> ut;
  bool ok = menetUtak([&](const MenetUt& x, bool) {
    if (!menetUtJo(x)) return true;
    int ev, ho, nap; osszDatum(x.e + tz, ev, ho, nap); int h = ev * 12 + ho - 1; bool van = false;
    for (auto& y : hok) if (y.h == h) { y.db++; y.km += x.km; van = true; }
    if (!van) hok.push_back({ h, 1, x.km });
    if (kh) { if (h == kh && ut.size() < 400) ut.push_back(x); }
    else if (tol) { if (x.u > tol) { if (ut.size() < 80) ut.push_back(x); else marad++; } }
    else { if (ut.size() == 80) ut.erase(ut.begin()); ut.push_back(x); }
    return true;
  });
  if (!ok) { httpd_resp_set_status(r, "503 Service Unavailable"); return httpd_resp_sendstr(r, "ERR"); }
  TelKi* k = (TelKi*)malloc(sizeof(TelKi)); if (!k) return httpd_resp_send_500(r);
  k->r = r; k->n = 0; k->jo = true; char s[160];
  httpd_resp_set_type(r, "application/json; charset=utf-8"); httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  telIr(*k, "{\"u\":[");
  for (size_t i = 0; i < ut.size(); i++) {
    const MenetUt& a = ut[i];
    snprintf(s, sizeof s, "%s[%lu,%lu,%d,%lu,%u,%d,%d,%d,%d,%d]", i ? "," : "", (unsigned long)a.e, (unsigned long)a.u, (int)lroundf(a.km * 10), (unsigned long)a.mt,
             (unsigned)a.max, a.fel, a.le, a.mn, a.mx, menetUtCsonka(a) ? 1 : 0);
    telIr(*k, s);
  }
  telIr(*k, "],\"h\":[");
  for (size_t i = 0; i < hok.size(); i++) { snprintf(s, sizeof s, "%s[%d,%d,%d]", i ? "," : "", hok[i].h, hok[i].db, (int)lroundf(hok[i].km * 10)); telIr(*k, s); }
  snprintf(s, sizeof s, "],\"m\":%d}", marad); telIr(*k, s);
  if (k->jo && k->n) k->jo = httpd_resp_send_chunk(r, k->b, k->n) == ESP_OK;
  bool jo = k->jo; free(k);
  return jo && httpd_resp_send_chunk(r, nullptr, 0) == ESP_OK ? ESP_OK : ESP_FAIL;
}
// 30: osszesito + traffipax-naplo (a legujabb elol): kn = [ido, hatar, sebesseg, lat, lon, jelzo]
static esp_err_t telOssz(httpd_req_t* r) {
  if (!telSajat(r)) return ESP_OK;
  struct Mas { OsszAdat a; NkSor n[NK_MAX]; }; Mas* m = (Mas*)malloc(sizeof(Mas)); TelKi* k = (TelKi*)malloc(sizeof(TelKi));
  if (!m || !k) { free(m); free(k); return httpd_resp_send_500(r); }
  { OsszZaro z; m->a = ossz; memcpy(m->n, nkSor, sizeof nkSor); }
  const OsszAdat& a = m->a; k->r = r; k->n = 0; k->jo = true; char s[240];
  httpd_resp_set_type(r, "application/json; charset=utf-8"); httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  #define U(x) (unsigned long)(x)
  snprintf(s, sizeof s, "{\"k\":%lu,\"m\":[%lu,%lu,%lu,%lu,%lu,%lu],\"n\":[%lu,%lu,%lu],\"s\":[%lu,%lu,%lu],", U(a.kezd), U(a.mOssz), U(a.mEv), U(a.mHo), U(a.mNap), U(a.mA), U(a.mB), U(a.ev), U(a.ho), U(a.nap), U(a.sHalad), U(a.sAll), U(a.sUzem)); telIr(*k, s);
  snprintf(s, sizeof s, "\"mx\":[%lu,%lu],\"cs\":[%ld,%lu],\"em\":%lu,\"hu\":[%lu,%lu],\"hn\":[%lu,%lu],\"db\":[%lu,%lu],\"kd\":[%lu,%lu,%lu],\"kn\":[", U(a.vMax), U(a.vMaxI), (long)a.csucs, U(a.csucsI), U(a.emel), U(a.hutM), U(a.hutI), U(a.hnapM), U(a.hnapI), U(a.utDb), U(a.napDb), U(a.kz), U(a.kp), U(a.ki)); telIr(*k, s);
  for (int i = 0; i < a.nkDb; i++) { const NkSor& n = m->n[(a.nkFej - 1 - i + NK_MAX * 2) % NK_MAX];
    snprintf(s, sizeof s, "%s[%lu,%u,%u,%ld,%ld,%u]", i ? "," : "", U(n.ido), n.hatar, n.seb, (long)n.la, (long)n.lo, n.jelzo); telIr(*k, s); }
  #undef U
  telIr(*k, "]}"); free(m);
  if (k->jo && k->n) k->jo = httpd_resp_send_chunk(r, k->b, k->n) == ESP_OK;
  bool jo = k->jo; free(k);
  return jo && httpd_resp_send_chunk(r, nullptr, 0) == ESP_OK ? ESP_OK : ESP_FAIL;
}
// 30: szervizkonyv. Az ESP nem ertelmezi, csak tarolja; sajat Preferences, mert ez masik szal
// az NVS osszesen 16 KB: a regi es az uj szervizkonyv egyutt is elfer
const size_t SZERVIZ_MAX = 2000; static volatile bool telAllVan = true;
static esp_err_t telSzerviz(httpd_req_t* r) {
  if (!telSajat(r)) return ESP_OK;
  Preferences sp; httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  if (r->method == HTTP_GET) {
    sp.begin("szerviz", true); size_t n = sp.getBytesLength("j"); char* b = n && n <= SZERVIZ_MAX ? (char*)malloc(n) : nullptr;
    if (b) n = sp.getBytes("j", b, n);
    sp.end(); httpd_resp_set_type(r, "application/json; charset=utf-8");
    esp_err_t e = b ? httpd_resp_send(r, b, n) : httpd_resp_sendstr(r, "null"); free(b); return e;
  }
  httpd_resp_set_type(r, "text/plain; charset=utf-8"); char h[4] = "";
  if (httpd_req_get_hdr_value_str(r, "X-Tempomat", h, sizeof h) != ESP_OK || r->content_len < 2 || r->content_len > SZERVIZ_MAX) { httpd_resp_set_status(r, "400 Bad Request"); return httpd_resp_sendstr(r, "ERR Túl hosszú vagy hibás szervizkönyv."); }
  size_t n = r->content_len, i = 0; char* b = (char*)malloc(n); if (!b) return httpd_resp_send_500(r);
  while (i < n) { int k = httpd_req_recv(r, b + i, n - i); if (k <= 0) { free(b); return ESP_FAIL; } i += k; }
  const char* v = nullptr; nvs_stats_t st;
  if (!telAllVan) v = "ERR Ez csak álló motornál megy.";
  else if (b[0] != '{' || b[n - 1] != '}') v = "ERR Hibás szervizkönyv.";
  else if (nvs_get_stats(nullptr, &st) == ESP_OK && st.free_entries < n / 32 + 140) v = "ERR Megtelt a beállítások tárhelye.";   // egy lap (126) az NVS-nek kell
  else { sp.begin("szerviz", false); if (sp.putBytes("j", b, n) != n) v = "ERR Nem sikerült elmenteni."; sp.end(); }
  free(b); return httpd_resp_sendstr(r, v ? v : "OK");
}
static void telSzerver() {
  if (telSrv) return;
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.stack_size = 8192; c.max_open_sockets = 4; c.lru_purge_enable = true; c.task_priority = 1; c.max_uri_handlers = 16;   // 29: a /utak.json a 8. cim      // a loop()-pal azonos rang: felvaltva futnak
  if (httpd_start(&telSrv, &c) != ESP_OK) { telSrv = nullptr; Serial.println("Telefon: a weboldal NEM indult el."); return; }
  const httpd_uri_t u[] = { { "/", HTTP_GET, telFo, nullptr }, { "/a.json", HTTP_GET, telAdat, nullptr }, { "/p", HTTP_POST, telParancs, nullptr },
                            { "/ut.csv", HTTP_GET, telUt, nullptr }, { "/ut.gpx", HTTP_GET, telUt, nullptr }, { "/utak.json", HTTP_GET, telUtak, nullptr },
                            { "/ikon.png", HTTP_GET, telIkon, nullptr }, { "/apple-touch-icon.png", HTTP_GET, telIkon, nullptr },
                            { "/ossz.json", HTTP_GET, telOssz, nullptr }, { "/skam.json", HTTP_GET, telSkam, nullptr }, { "/szerviz", HTTP_GET, telSzerviz, nullptr }, { "/szerviz", HTTP_POST, telSzerviz, nullptr } };   // 27 (a szerver alapbol legfeljebb 8 cimet enged: a 29-ben max_uri_handlers = 16)
  for (auto& x : u) httpd_register_uri_handler(telSrv, &x);
}

// a setup() VEGEN, a wifiIndit() utan
void telIndul() {
  telZar = xSemaphoreCreateMutex(); telKesz = xSemaphoreCreateBinary();
  pref.begin("tel", true);
  telNev = pref.getString("n", ""); telJel = pref.getString("p", ""); telRejt = pref.getBool("h", true);
  telAuto = pref.getBool("auto", true); telRec = pref.getBool("rec", true); telCam = pref.getBool("cam", true); telMentes = pref.getBool("ment", true); menetSajatLevel = pref.getBool("smail", true); telMozgF = pref.getBool("mozgf", false); egysKi = pref.getBool("ki", false);
  menetMinKm = constrain(pref.getInt("mkm", 1), 1, 400);   // 27
  menetTavM = constrain(pref.getInt("tav", 70), 5, 200);   // 29
  pref.end();
  // 32.1: gyujtasraadaskor mindig KI; csak a sajat frissites utani ujraindulas (SW) tartja meg, hogy utana a Nano is johessen
  if (telMozgF && esp_reset_reason() != ESP_RST_SW) { telMozgF = false; pref.begin("tel", false); pref.putBool("mozgf", false); pref.end(); }
  if (!telNev.length() || telJel.length() < 8) {
    WiFi.mode(wifiAktiv ? WIFI_AP_STA : WIFI_AP);        // bekapcsolt radioval az esp_random() valodi veletlen
    const char* abc = "abcdefghjkmnpqrstuvwxyz23456789"; telJel = "";
    for (int i = 0; i < 10; i++) telJel += abc[esp_random() % 31];
    if (!telNev.length()) telNev = "Tempomat";
    telMent();
  }
  apBe(); telSzerver();
  if (!telCam) Serial.println("FIGYELEM: a KAMERAJELZES KI VAN KAPCSOLVA (a telefonos oldal tetejen visszakapcsolhato).");   // 26
}
void telKiir() {
  Serial.printf("Telefon: halozat \"%s\", jelszo \"%s\", %s, %s, %d telefon | http://192.168.4.1\n", telNev.c_str(), telJel.c_str(),
                telRejt ? "rejtett" : "lathato", apFut ? "BE" : "KI", telDb());
}
void telSoros(const String& p) {                         // "ap ..." az USB soros monitorrol
  if (p == "ap") { telKiir(); return; }
  if (p == "ap be") { apBe(); return; }
  if (p == "ap ki") { apKi("kezi parancs"); return; }
  int s = p.indexOf('|'), h = p.length() - s - 1;
  if (s < 4 || s - 3 > 32 || h < 8 || h > 63) { Serial.println("Hasznalat: ap | ap be | ap ki | ap <nev>|<jelszo, legalabb 8 karakter>"); return; }
  telNev = p.substring(3, s); telJel = p.substring(s + 1); telMent(); tApUjra = millis(); telKiir();
}
// 26: a Nano-csomag atkuldese elott: az oldal kiirja, hogy a kapcsolat 1-2 percre megszakad (ha telefon van rajta)
void telNanoFrissJelez(bool varhat) {
  if (!apFut || !telDb()) return;
  telNf = true; telJsonKesz();
  if (varhat) { unsigned long t0 = millis(); while (millis() - t0 < 2500) delay(10); }   // az oldal masodpercenkent kerdez
  telNf = false;
}
void telLepes() {                                        // a loop()-bol
  telAllVan = telAll() && !otaFut;                        // 30
  bool vv = false;
  for (int i = 0; i < TEL_SOR_DB; i++) { int v = telVar[i]; if (v < 0) continue;                       // 30: sorban allo beallitasok
    const char* e = telVegrehajt(String(TEL_SOR[i]) + " " + v); if (e) Serial.printf("Telefon: %s %d: %s\n", TEL_SOR[i], v, e);
    vv = true; telJsonKesz(); telVar[i].compare_exchange_strong(v, -1); }                                 // ha kozben ujabb jott, a kovetkezo korben az jon
  if (vv) telJsonKesz();
  if (nanoKamGomb) { nanoKamGomb = false; const char* e = skKoppint(); if (e) Serial.printf("CRUISE hosszan: %s\n", e); telJsonKesz(); }   // 36
  if (telCmdVan) {
    String c = telCmd; const char* e = telVegrehajt(c);
    snprintf(telVal, sizeof telVal, e ? "ERR %s" : "OK", e); telJsonKesz();
    telCmdVan = false; xSemaphoreGive(telKesz);
  }
  if (otaFut) return;
  if (tApUjra && (long)(millis() - tApUjra) >= 0) { tApUjra = 0; apKi("uj beallitas"); apBe(); }
  static unsigned long t = 0; if (millis() - t < 250) return; t = millis();
  bool f = fix && millis() - utolsoFix < 3000;
  static bool ment = false; static unsigned long tAll = 0;
  if (f && sebKmh > 15) { ment = true; tAll = 0; }
  else if (ment && f && sebKmh < 3) { if (!tAll) tAll = millis(); else if (millis() - tAll > TEL_ALL_MS) { ment = false; tAll = 0; if (!egysKi) apBe(); } }
  if (!apFut) return;
  bool van = telDb() > 0;
  if (van != telVolt) { telVolt = van; Serial.printf("Telefon: %s\n", van ? "csatlakozott" : "lecsatlakozott"); }
  if (van) {
    tApIg = millis() + TEL_KI_MS; telJsonKesz();
    static unsigned long tb = 0; if (telNano() && millis() - tb > (tL.length() ? 10000UL : 1000UL)) { tb = millis(); NANO.println("B L"); }
  } else if ((long)(millis() - tApIg) >= 0) apKi("5 perce nincs rajta telefon");
}
