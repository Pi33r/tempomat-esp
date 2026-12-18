// =============================================================================
// nano_frissito.h - a Nano R4 frissitese a GitHubrol, az ESP-n at (ESP_traffipax_13-tol)
// Claude (chat), 2026-12-18. A Nano oldali parja: "Nano R4 sajat bootloader (Claude)" (Claude Code),
// protokoll: tb/common/tb_proto.h  (TB READY / K / H / D / F / R, 115200 8N1, D0/D1 <-> ESP GPIO20/21).
//
// MUKODES
//   * Egyszeri parositas: "nanoid" parancs (USB soros monitoron) -> az ESP reseteli a Nanot (GPIO4),
//     a bootloader B reszebe lep, kiolvassa a Nano egyedi azonositojat (UID), elmenti (NVS "nano"),
//     majd 'R'-rel visszainditja a Nanot.  (Csak ha a Nanon mar a sajat bootloader van!)
//   * Induláskor, a WiFi-s GitHub-ellenorzes utan (allo jarmunel), ha van mentett UID:
//       GitHub:  nano/<UID>/verzio.txt   (egy szam)
//                nano/<UID>/tempomat.tpfw (az ALAIRT + TITKOSITOTT csomag, csak erre a Nanora jo)
//     Ha a szam nagyobb, mint az utoljara sikeresen beirt (NVS), a .tpfw-t letolti az ESP
//     HASZNALATON KIVULI OTA-teruletere (1,9 MB; az ESP sajat programjat nem erinti), ellenorzi
//     (meret, "TPFW", UID, verzio), majd a WiFi-tol FUGGETLENUL atkuldi a Nanonak.
//     Hiba eseten azonnal meg 2-szer ujraprobalja a mar letoltott fajlbol (a Nano kozben a
//     bootloaderben var, a tempomat nem fut -> a TS5A a gyari gazon van).
//   * Az ellenorzest (alairas, UID, kivonat) a NANO vegzi; az ESP csak szallit.
//   * "atjaro" parancs: a laptop (tempomat_fw.py kulcsbeiras / info / feltolt) az ESP USB-jen at
//     beszelhet a Nano bootloaderevel - USB-soros atalakito nem kell. Kilepes: ESP reset / USB ki.
//   * "nanof" parancs: kezzel elinditja a Nano-frissites ellenorzeset (WiFi kell).
// =============================================================================
#pragma once
#include <esp_ota_ops.h>
#include <esp_partition.h>
void wifiKi(const char* ok);   // az .ino-ban

const char* GH_NANO_ALAP = "https://raw.githubusercontent.com/Pi33r/tempomat-esp/main/nano/";
const uint32_t TB_HDR = 192, TB_DARAB = 1024, TB_APP_MAX = 0x3B000 - 0x4000;
const char TB_MAGIC_8[8] = { 0x1b, 'T', 'B', 'O', 'O', 'T', '!', '\n' };

String nanoUid = "";          // 32 hex, NVS-bol
int    nanoVer = 0;           // az utoljara sikeresen beirt Nano-verzio
bool   nanoFrissKesz = false; // ebben a WiFi-ciklusban mar megnezte

void nanoBetolt() {
  pref.begin("nano", true); nanoUid = pref.getString("uid", ""); nanoVer = pref.getInt("ver", 0); pref.end();
}
void nanoMent() {
  pref.begin("nano", false); pref.putString("uid", nanoUid); pref.putInt("ver", nanoVer); pref.end();
}

static uint32_t tbCrc32(const uint8_t* p, size_t n, uint32_t c = 0xFFFFFFFFu) {
  while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u))); }
  return c;
}
static void tbU32(uint8_t* p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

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

// Nano reset (GPIO4 -> BAT54 -> RST: LOW = reset), majd a varazsszo ismetlese, amig a B resz jelentkezik
static String tbBelep(uint32_t varMs = 3000) {
  while (NANO.available()) NANO.read();
  pinMode(PIN_NANO_RST, OUTPUT); digitalWrite(PIN_NANO_RST, LOW); delay(20);
  pinMode(PIN_NANO_RST, INPUT);                                   // elengedjuk (a dioda zar)
  String buf; uint32_t t0 = millis();
  while (millis() - t0 < varMs) {
    NANO.write((const uint8_t*) TB_MAGIC_8, 8);
    uint32_t t1 = millis();
    while (millis() - t1 < 20) {
      while (NANO.available()) { char c = NANO.read(); if (buf.length() < 200) buf += c; }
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

// "nanoid": egyszeri parositas
void nanoParosit() {
  Serial.println("Nano: belepes a bootloaderbe (reset)...");
  String r = tbBelep();
  if (!r.length()) {
    Serial.println("Nano: NEM jelentkezett. Van-e mar sajat bootloader a Nanon, es be van-e kotve a reset-vezetek (ESP GPIO4 -> dioda -> Nano RST)?");
    return;
  }
  Serial.printf("Nano: %s\n", r.c_str());
  int i = r.indexOf(" ID ");
  if (i > 0) {
    nanoUid = r.substring(i + 4, i + 4 + 32); nanoUid.toUpperCase(); nanoMent();
    Serial.printf("Nano UID elmentve: %s  (GitHub-mappa: nano/%s/)\n", nanoUid.c_str(), nanoUid.c_str());
  }
  if (r.endsWith("KEY 0")) Serial.println("FIGYELEM: a Nanoban meg NINCS kulcs -> laptoprol: 'atjaro' + tempomat_fw.py kulcsbeiras.");
  Serial.printf("Nano ujrainditas: %s\n", tbParancs('R', nullptr, 0, 1000).c_str());
}

// "atjaro": USB <-> Nano atlatszo hid (a laptopos tempomat_fw.py-nak). Az ESP tobbi resze all.
void nanoAtjaro() {
  Serial.println("ATJARO: Nano reset, utana minden bajt atmegy USB <-> Nano. Kilepes: ESP reset / USB kihuzasa.");
  Serial.flush(); delay(100);
  szin = '0';
  pinMode(PIN_NANO_RST, OUTPUT); digitalWrite(PIN_NANO_RST, LOW); delay(20); pinMode(PIN_NANO_RST, INPUT);
  uint8_t b[256];
  for (;;) {
    int n = Serial.available(); if (n > 0) { n = Serial.readBytes(b, min(n, 256)); NANO.write(b, n); }
    n = NANO.available();       if (n > 0) { n = NANO.readBytes(b, min(n, 256)); Serial.write(b, n); }
    delay(0);
  }
}

// a letoltott csomag atkuldese a Nanonak (a csomag az OTA-teruleten van)
// 1 = siker, 0 = ujraprobalhato hiba, -1 = vegleges elutasitas (alairas / masik egyseg / formatum) - nem probaljuk ujra
static int nanoAtkuld(const esp_partition_t* p, uint32_t meret) {
  static uint8_t buf[TB_HDR > TB_DARAB + 6 ? TB_HDR : TB_DARAB + 6];
  String r = tbBelep();
  if (!r.length()) { Serial.println("Nano-frissites: a Nano bootloadere nem jelentkezett."); return 0; }
  Serial.printf("Nano: %s\n", r.c_str());
  if (r.endsWith("KEY 0")) { Serial.println("Nano-frissites: a Nanoban nincs kulcs -> NEM kuldok semmit."); tbParancs('R', nullptr, 0, 1000); return -1; }

  esp_partition_read(p, 0, buf, TB_HDR);
  r = tbParancs('H', buf, TB_HDR, 60000);                         // aláírás-ellenőrzés + törlés
  Serial.printf("Nano fejlec: %s\n", r.c_str());
  if (!r.startsWith("OK")) {                                      // torles ELOTT utasitotta el -> a regi program indul
    tbParancs('R', nullptr, 0, 1000);
    return (r.startsWith("ERR 1 ") || r.startsWith("ERR 14 ") || !r.length()) ? 0 : -1;
  }

  uint32_t adat = meret - TB_HDR, off = 0; int utolsoSzaz = -1;
  while (off < adat) {
    uint32_t n = min(TB_DARAB, adat - off);
    tbU32(buf, off); buf[4] = n & 0xFF; buf[5] = n >> 8;
    esp_partition_read(p, TB_HDR + off, buf + 6, n);
    bool jo = false;
    for (int prob = 0; prob < 3 && !jo; prob++) {
      r = tbParancs('D', buf, 6 + n, 5000);
      jo = r.startsWith("OK");
      if (!jo && !r.startsWith("ERR 1 ")) break;                   // csak atviteli (CRC) hibat probalunk ujra
    }
    if (!jo) { Serial.printf("Nano-frissites HIBA a %u. bajtnal: %s\n", (unsigned) off, r.c_str()); return 0; }
    off += n;
    int sz = (int) (100ULL * off / adat);
    if (sz / 10 != utolsoSzaz / 10) { Serial.printf("  Nano: %d%%\n", sz); utolsoSzaz = sz; }
    bool be = (millis() % 300) < 150; digitalWrite(PIN_LED, be ? HIGH : LOW); digitalWrite(PIN_LED_BE, be ? LOW : HIGH);
  }
  r = tbParancs('F', nullptr, 0, 10000);
  Serial.printf("Nano befejezes: %s\n", r.c_str());
  if (!r.startsWith("OK")) return 0;
  Serial.printf("Nano ujrainditas: %s\n", tbParancs('R', nullptr, 0, 1000).c_str());
  return 1;
}

// GitHub: van-e uj Nano-program ehhez a Nanohoz? Ha igen: letoltes + atkuldes.
// Visszateres: true = megnezte (akar volt uj, akar nem), false = nem erte el.
bool nanoFrissites(bool kezi) {
  if (!nanoUid.length()) { if (kezi) Serial.println("Nano: nincs parositva ('nanoid' parancs)."); return true; }
  if (WiFi.status() != WL_CONNECTED) { if (kezi) Serial.println("Nano: nincs WiFi."); return false; }
  String alap = String(GH_NANO_ALAP) + nanoUid + "/";
  WiFiClientSecure kl; kl.setInsecure();
  HTTPClient h; h.setTimeout(8000); int uj = -1;
  if (h.begin(kl, alap + "verzio.txt")) {
    int kod = h.GET();
    if (kod == 200) uj = h.getString().toInt();
    else if (kod == 404) { h.end(); if (kezi) Serial.println("Nano: a GitHubon nincs Nano-program ehhez az egyseghez."); return true; }
    h.end();
  }
  if (uj < 0) { Serial.println("Nano: a verzio.txt nem erheto el."); return false; }
  Serial.printf("Nano: beirt verzio %d, GitHubon %d\n", nanoVer, uj);
  if (uj <= nanoVer) { Serial.println("Nano: nincs ujabb, nincs letoltes."); return true; }
  pref.begin("nano", true); int rossz = pref.getInt("rossz", 0); pref.end();
  if (uj == rossz) { Serial.printf("Nano: a %d-es csomagot a Nano mar egyszer ELUTASITOTTA (alairas / egyseg) - nem probalom ujra.\n", uj); return true; }

  // letoltes az ESP hasznalaton kivuli OTA-teruletere
  const esp_partition_t* p = esp_ota_get_next_update_partition(NULL);
  if (!p) { Serial.println("Nano: nincs szabad OTA-terulet."); return true; }
  HTTPClient h2; h2.setTimeout(15000); h2.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  WiFiClientSecure kl2; kl2.setInsecure();
  if (!h2.begin(kl2, alap + "tempomat.tpfw") || h2.GET() != 200) { Serial.println("Nano: a .tpfw nem toltheto le."); h2.end(); return false; }
  int32_t meret = h2.getSize();
  if (meret <= (int32_t) TB_HDR || meret > (int32_t) (TB_HDR + TB_APP_MAX) || (uint32_t) meret > p->size) {
    Serial.printf("Nano: hibas meret (%d).\n", (int) meret); h2.end(); return true;
  }
  esp_partition_erase_range(p, 0, (meret + 4095) & ~4095);
  WiFiClient* s = h2.getStreamPtr(); static uint8_t b[1024]; int32_t kesz = 0; uint32_t tUtolso = millis();
  Serial.printf("Nano: letoltes (%d bajt)...\n", (int) meret);
  while (kesz < meret && millis() - tUtolso < 15000) {
    int n = s->available();
    if (n > 0) {
      n = s->readBytes(b, min((int32_t) n, min((int32_t) sizeof(b), meret - kesz)));
      esp_partition_write(p, kesz, b, n); kesz += n; tUtolso = millis();
      letoltesLed(kesz, meret);
    } else delay(2);
  }
  h2.end();
  if (kesz != meret) { Serial.println("Nano: a letoltes megszakadt."); NANO.println("L 0 0"); return false; }

  // gyors ellenorzes a fejlecbol (a valodi ellenorzest a Nano vegzi)
  uint8_t hdr[32]; esp_partition_read(p, 0, hdr, 32);
  char uidHex[33]; for (int i = 0; i < 16; i++) sprintf(uidHex + 2 * i, "%02X", hdr[8 + i]);
  uint32_t ver = hdr[24] | hdr[25] << 8 | hdr[26] << 16 | (uint32_t) hdr[27] << 24;
  if (memcmp(hdr, "TPFW", 4) || nanoUid != String(uidHex) || (int) ver != uj) {
    Serial.printf("Nano: a csomag nem ehhez a Nanohoz / verziohoz valo (UID %s, verzio %u). NEM kuldom.\n", uidHex, (unsigned) ver);
    return true;
  }
  wifiKi("Nano-frissites kovetkezik (a WiFi mar nem kell)");
  Serial.println("Nano-frissites: atkuldes a Nanonak (kb. 30-60 mp, NE aramtalanitsd!)");
  for (int prob = 1; prob <= 3; prob++) {
    int e = nanoAtkuld(p, meret);
    if (e < 0) {
      pref.begin("nano", false); pref.putInt("rossz", uj); pref.end();
      Serial.printf("Nano-frissites: a Nano ELUTASITOTTA a %d-es csomagot (a regi program fut tovabb). Nem probalom ujra.\n", uj);
      return true;
    }
    if (e > 0) {
      nanoVer = uj; nanoMent();
      Serial.printf("Nano-frissites KESZ: verzio %d.\n", uj);
      digitalWrite(PIN_LED, LOW); digitalWrite(PIN_LED_BE, HIGH);
      delay(1500); haromHosszu();                                  // a Nano mar az uj programmal fut
      return true;
    }
    Serial.printf("Nano-frissites: %d. proba sikertelen.\n", prob);
    delay(1000);
  }
  Serial.println("Nano-frissites: SIKERTELEN. A Nano a bootloaderben var; a kovetkezo inditaskor ujraprobalja.");
  digitalWrite(PIN_LED, LOW); digitalWrite(PIN_LED_BE, HIGH);
  return true;
}
