// =============================================================================
// menetnaplo.h - utvonal rogzitese az ESP sajat memoriajaba + kuldese (ESP_traffipax_24, PROBA)
// Claude (chat), 2026-12-24. A 23-as valtozat helyett (az nem lett kiadva).
//
// ROGZITES
//   * Egyenesben 70 m-enkent egy pont (50 km/h-nal kb. 5 mp), KANYARBAN surubben: ha az utolso pont ota
//     15 fokot fordultunk, de legalabb 10 m-enkent.
//   * Ha a GPS-sebesseg 0 (2 km/h alatt, mert a GPS allva is ugral): egy pont a megallas helyerol.
//   * Ha 3 mp-ig 0, vagy 3 mp-ig nincs GPS-jel: a RAM-ban gyult szakasz a flashbe kerul.
//   * Ha megallas nelkul megtelik a RAM-puffer (512 pont), menet kozben is kiirja.
//   * Ha a terulet megtelt, a LEGREGEBBI 4 KB-os darabot torli, es oda ir tovabb (korkoros).
//
// HOL: a 128 KB-os SPIFFS-terulet VEGEN 48 KB. Az elejen a Nano visszaallasi csomagja van (nyersen irva!),
//   ezert ide fajlrendszert tenni TILOS. Ha a visszaallasi csomag 80 KB fole no, a naplo NEM ir (a csomag az elso).
//
// FORMATUM ("MTN2"): 4 KB-os szektor = 16 bajt fejlec + 510 x 8 bajtos hely.
//   Pont az elozohoz kepest: 1 hely (8 bajt). Teljes pont (szektor elejen, ujrainditas utan, nagy ugrasnal): 3 hely.
//   Mindkettoben ellenorzo osszeg; serules utan a kovetkezo teljes ponttol olvas tovabb.
//   Kb. 5500 pont fer el (egyenesben kb. 380 km, vegyes uton becsulve 150-250 km).
//
// KULDES: mindig a frissites-ellenorzes UTAN (lasd frissitesKezel), a Bence Google-fiokjaban futo Apps Scriptnek.
//   "gs <webcim>|<kulcs>" egyszer; az NVS-ben van, NEM a (nyilvanos) programban. A Google tanusitvanyat ellenorzi.
//   Csak a Google visszaigazolasa utan szamit elkuldottnek.
// =============================================================================
#pragma once
#include <esp_partition.h>
#include "google_ca.h"

const float    MENET_TAV_M   = 70.0f;       // pontok tavolsaga egyenesben
const float    MENET_KANYAR_M = 10.0f;      // kanyarban legalabb ennyi
const float    MENET_KANYAR_FOK = 15.0f;    // ennyi fordulas utan uj pont
const float    MENET_KANYAR_SEB = 10.0f;    // km/h: ez alatt a GPS-irany bizonytalan
const float    MENET_NULLA   = 2.0f;        // km/h: ez alatt "0"
const float    MENET_INDUL   = 5.0f;        // km/h: az elso pont csak e folott
const uint32_t MENET_ALL_MS  = 3000;        // ennyi "0" (vagy jel nelkul) utan ment
const uint32_t MENET_OFF     = 0x14000;     // a SPIFFS-teruleten belul: 80 KB-tol
const int      MENET_SZEKT   = 12;          // 12 x 4 KB
const int      MENET_HELY    = 510;         // 8 bajtos hely szektoronkent
const int      MENET_RAM     = 512;         // RAM-puffer (8 KB)
const uint32_t MENET_MAGIC   = 0x324E544DUL; // "MTN2"
const uint32_t MENET_SZUNET_S = 600;        // ennyi mp kihagyas utan uj ut
const int16_t  MENET_TELJES  = -32768;      // a teljes pont jele

struct MenetPont { uint32_t ido; int32_t la, lo; int16_t mag; uint8_t seb; };     // la, lo: fok x 1e6
struct __attribute__((packed)) MenetKul { int16_t dla, dlo; uint8_t dt; uint8_t seb; int8_t dmag; uint8_t ell; };
struct __attribute__((packed)) MenetTel { int16_t jel, mag; int32_t la, lo; uint32_t ido; uint8_t seb; uint8_t ures[6]; uint8_t ell; };
struct __attribute__((packed)) MenetFej { uint32_t magic, sorsz, fordSorsz, naplo; };   // naplo = a naplo veletlen azonositoja
static_assert(sizeof(MenetKul) == 8 && sizeof(MenetTel) == 24 && sizeof(MenetFej) == 16, "menetnaplo: meret");

static MenetPont menetRam[MENET_RAM];
int      menetRamDb = 0;
uint32_t menetElveszett = 0, menetIrasHiba = 0, menetIrasMs = 0;
uint32_t gpsIdo = 0; int gpsMag = 0;        // a nmea() tolti: UTC masodperc (1970-tol), tengerszint feletti m
static bool     menetKesz = false;          // a flash-allapot be van olvasva
static int      menetAkt = -1, menetHely = MENET_HELY;
static uint32_t menetSorsz = 0, menetNaplo = 0;
static MenetPont menetAlap; static bool menetAlapJo = false;    // az utolso kiirt pont (ehhez kepest kulonbseg)

static uint8_t menetEll(const void* p, int n) {
  uint8_t c = 0x5A; const uint8_t* b = (const uint8_t*)p;
  for (int i = 0; i < n; i++) { c ^= b[i]; for (int k = 0; k < 8; k++) c = (c & 0x80) ? (c << 1) ^ 0x07 : c << 1; }
  return c;
}
// UTC datum -> 1970-tol eltelt masodperc
uint32_t menetUtc(int ev, int ho, int nap, int o, int p, int mp) {
  ev -= ho <= 2; int era = ev / 400; int yoe = ev - era * 400;
  int doy = (153 * (ho + (ho > 2 ? -3 : 9)) + 2) / 5 + nap - 1;
  long d = era * 146097L + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468L;
  return (uint32_t)d * 86400UL + o * 3600UL + p * 60UL + mp;
}
static void menetIdoSzoveg(uint32_t t, char* ki, size_t n) {
  long z = t / 86400 + 719468L; uint32_t r = t % 86400;
  int era = z / 146097; int doe = z - era * 146097L; int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int doy = doe - (365 * yoe + yoe / 4 - yoe / 100); int mp = (5 * doy + 2) / 153;
  int nap = doy - (153 * mp + 2) / 5 + 1, ho = mp + (mp < 10 ? 3 : -9), ev = yoe + era * 400 + (ho <= 2);
  snprintf(ki, n, "%04d-%02d-%02dT%02d:%02d:%02dZ", ev, ho, nap, (int)(r / 3600), (int)(r / 60 % 60), (int)(r % 60));
}

// a naplo helye, vagy nullptr, ha nem hasznalhato (a visszaallasi csomag belelogna)
static const esp_partition_t* menetHol() {
  const esp_partition_t* p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, NULL);
  if (!p || p->size < MENET_OFF + (uint32_t)MENET_SZEKT * 4096) return nullptr;
  if (elozoVer && elozoCim == p->address && elozoOff + elozoMeret > MENET_OFF) return nullptr;
  return p;
}
static uint32_t menetCim(int s, int hely) { return MENET_OFF + s * 4096UL + 16 + hely * 8UL; }
static bool menetFej(const esp_partition_t* p, int s, MenetFej& f) {
  return esp_partition_read(p, MENET_OFF + s * 4096UL, &f, sizeof f) == ESP_OK && f.magic == MENET_MAGIC && f.fordSorsz == ~f.sorsz;
}
static bool menetUres(const void* r, int n) { const uint8_t* b = (const uint8_t*)r; for (int i = 0; i < n; i++) if (b[i] != 0xFF) return false; return true; }

static void menetBetolt(const esp_partition_t* p) {      // hol tartunk? (legnagyobb sorszamu szektor, utolso foglalt hely)
  menetAkt = -1; menetSorsz = 0; menetHely = MENET_HELY; menetAlapJo = false; MenetFej f; uint8_t r[8];
  for (int s = 0; s < MENET_SZEKT; s++) if (menetFej(p, s, f) && f.sorsz > menetSorsz) { menetSorsz = f.sorsz; menetNaplo = f.naplo; menetAkt = s; }
  if (menetAkt >= 0) {
    int i = MENET_HELY;
    while (i > 0 && esp_partition_read(p, menetCim(menetAkt, i - 1), r, 8) == ESP_OK && menetUres(r, 8)) i--;
    menetHely = i;
  } else menetNaplo = esp_random();                       // uj naplo
  menetKesz = true;
}
static bool menetUjSzektor(const esp_partition_t* p) {    // a kovetkezo (legregebbi) szektor torlese
  int s = (menetAkt + 1) % MENET_SZEKT; uint32_t cim = MENET_OFF + s * 4096UL;
  MenetFej f = { MENET_MAGIC, menetSorsz + 1, ~(menetSorsz + 1), menetNaplo };
  if (esp_partition_erase_range(p, cim, 4096) != ESP_OK || esp_partition_write(p, cim, &f, sizeof f) != ESP_OK) return false;
  menetAkt = s; menetSorsz++; menetHely = 0; menetAlapJo = false; return true;
}
// egy pont becsomagolasa; visszateres: hany 8 bajtos hely (1 vagy 3)
static int menetCsomagol(const MenetPont& r, uint8_t* ki) {
  if (menetAlapJo) {
    int32_t a = r.la - menetAlap.la, b = r.lo - menetAlap.lo; int m = r.mag - menetAlap.mag;
    if (r.ido >= menetAlap.ido && r.ido - menetAlap.ido <= 250 && abs(a) < 32000 && abs(b) < 32000 && m >= -127 && m <= 127) {
      MenetKul k = { (int16_t)a, (int16_t)b, (uint8_t)(r.ido - menetAlap.ido), r.seb, (int8_t)m, 0 };
      k.ell = menetEll(&k, 7); memcpy(ki, &k, 8); return 1;
    }
  }
  MenetTel t = { MENET_TELJES, r.mag, r.la, r.lo, r.ido, r.seb, { 0, 0, 0, 0, 0, 0 }, 0 };
  t.ell = menetEll(&t, 23); memcpy(ki, &t, 24); return 3;
}
// a RAM-ban levo pontok kiirasa. Visszateres: true = minden kiirva
bool menetMent(const char* miert) {
  if (!menetRamDb) return true;
  const esp_partition_t* p = menetHol();
  if (!p) { menetKesz = false; return false; }
  if (!menetKesz) menetBetolt(p);
  uint32_t t0 = millis(); int i = 0; bool jo = true;
  while (i < menetRamDb && jo) {
    if (menetHely > MENET_HELY - 3 && !menetUjSzektor(p)) { jo = false; break; }
    static uint8_t b[256]; int n = 0, k = 0;               // egyszerre legfeljebb 256 bajt
    while (i + k < menetRamDb && n + 24 <= (int)sizeof b && menetHely + n / 8 <= MENET_HELY - 3) {
      n += 8 * menetCsomagol(menetRam[i + k], b + n);
      menetAlap = menetRam[i + k]; menetAlapJo = true; k++;
    }
    if (esp_partition_write(p, menetCim(menetAkt, menetHely), b, n) != ESP_OK) { menetHely = MENET_HELY; menetAlapJo = false; jo = false; break; }
    menetHely += n / 8; i += k;
  }
  if (i) { memmove(menetRam, menetRam + i, (menetRamDb - i) * sizeof(MenetPont)); menetRamDb -= i; }
  menetIrasMs = millis() - t0; if (!jo) menetIrasHiba++;
  Serial.printf("Menet: %d pont mentve (%s), %lu ms%s\n", i, miert, (unsigned long)menetIrasMs, jo ? "" : " - IRASI HIBA");
  return jo;
}

static bool menetVan = false; static double menetLa, menetLo; static float menetIr = 0;   // az utolso rogzitett pont
static void menetPont(double la, double lo, float kmh, float ir, uint32_t ido) {
  if (menetRamDb >= MENET_RAM) { menetElveszett++; return; }
  MenetPont& r = menetRam[menetRamDb++];
  r.ido = ido; r.la = (int32_t)lround(la * 1e6); r.lo = (int32_t)lround(lo * 1e6); r.mag = (int16_t)gpsMag;
  r.seb = kmh > 255 ? 255 : (uint8_t)(kmh + 0.5f);
  menetVan = true; menetLa = la; menetLo = lo; menetIr = ir;
}
// 200 ms-onkent hivjuk. van = friss GPS-pozicio
void menetLepes(bool van, double la, double lo, float kmh, float ir, uint32_t ido) {
  static uint32_t tNulla = 0; static bool all = false, mentve = false;
  uint32_t m = millis();
  if (van && ido) {
    bool nulla = kmh < MENET_NULLA;
    float d = menetVan ? tavolsag(menetLa, menetLo, la, lo) : 0;
    if (!menetVan) { if (kmh >= MENET_INDUL) menetPont(la, lo, kmh, ir, ido); }
    else if (d >= MENET_TAV_M || (nulla && !all && d >= 10)
             || (d >= MENET_KANYAR_M && kmh >= MENET_KANYAR_SEB && szogKul(ir, menetIr) >= MENET_KANYAR_FOK)) menetPont(la, lo, nulla ? 0 : kmh, ir, ido);
    if (!nulla) { all = false; mentve = false; }
    else if (!all) { all = true; mentve = false; tNulla = m; }
  } else if (!all) { all = true; mentve = false; tNulla = m; }     // nincs jel: ugyanugy 3 mp utan ment
  if (all && !mentve && m - tNulla >= MENET_ALL_MS) { mentve = true; menetMent(van ? "allunk" : "nincs GPS-jel"); }
  if (menetRamDb >= MENET_RAM - 24) {                              // megallas nelkul megtelt: menet kozben is
    static uint32_t tProba = 0; if (!tProba || m - tProba > 10000) { tProba = m; menetMent("megtelt a RAM-puffer"); }
  }
}

// vegigmegy a tarolt pontokon idorendben: f(pont, szektor-sorszam, a pont VEGE a szektorban)
template <class F> int menetBejar(F f) {
  const esp_partition_t* p = menetHol(); if (!p) return -1;
  if (!menetKesz) menetBetolt(p);
  if (menetAkt < 0) return 0;
  int db = 0; MenetFej h; uint8_t b[24]; unsigned long tL = millis();
  for (int k = 1; k <= MENET_SZEKT; k++) {
    int s = (menetAkt + k) % MENET_SZEKT; if (!menetFej(p, s, h)) continue;
    MenetPont r = {}; bool jo = false; int i = 0, vege = s == menetAkt ? menetHely : MENET_HELY;
    while (i < vege) {
      if (millis() - tL >= 200) { tL = millis(); NANO.println("L 0 0"); }   // a Nano kozben is kapjon uzenetet
      if (esp_partition_read(p, menetCim(s, i), b, 8) != ESP_OK) break;
      MenetKul d; memcpy(&d, b, 8);
      if (d.dla == MENET_TELJES && i + 3 <= vege && esp_partition_read(p, menetCim(s, i), b, 24) == ESP_OK) {
        MenetTel t; memcpy(&t, b, 24);
        if (menetEll(&t, 23) == t.ell) { r = { t.ido, t.la, t.lo, t.mag, t.seb }; jo = true; i += 3; f(r, h.sorsz, i); db++; continue; }
      } else if (jo && !menetUres(b, 8) && menetEll(&d, 7) == d.ell) {
        r.la += d.dla; r.lo += d.dlo; r.ido += d.dt; r.mag += d.dmag; r.seb = d.seb; i++; f(r, h.sorsz, i); db++; continue;
      }
      jo = false; i++;                                             // serult / ures hely: a kovetkezo teljes pontig kihagyjuk
    }
  }
  return db;
}

// ---------------- kuldes ----------------
String menetGsId = "", menetGsKulcs = "";                          // NVS "menet"
uint32_t menetKSorsz = 0, menetKNaplo = 0; int menetKHely = 0;     // eddig van elkuldve
static bool menetUj(uint32_t so, int ve) { return menetKNaplo != menetNaplo || so > menetKSorsz || (so == menetKSorsz && ve > menetKHely); }
void menetNvsBe() {
  pref.begin("menet", true);
  menetGsId = pref.getString("id", ""); menetGsKulcs = pref.getString("k", "");
  menetKSorsz = pref.getUInt("ks", 0); menetKHely = pref.getInt("kh", 0); menetKNaplo = pref.getUInt("kn", 0);
  pref.end();
}
static void menetKuldve(uint32_t so, int he) {
  menetKSorsz = so; menetKHely = he; menetKNaplo = menetNaplo;
  pref.begin("menet", false); pref.putUInt("ks", so); pref.putInt("kh", he); pref.putUInt("kn", menetNaplo); pref.end();
}
void menetGsBeallit(const String& p) {                             // https://script.google.com/macros/s/<ID>/exec|<kulcs>
  int a = p.indexOf("https://script.google.com/macros/s/"), e = p.indexOf("/exec|");
  if (a != 0 || e < 40) { Serial.println("Hasznalat: gs https://script.google.com/macros/s/.../exec|<kulcs>"); return; }
  menetGsId = p.substring(35, e); menetGsKulcs = p.substring(e + 6);
  pref.begin("menet", false); pref.putString("id", menetGsId); pref.putString("k", menetGsKulcs); pref.end();
  Serial.println("Menet: a Google-cim es a kulcs elmentve.");
}
// egy keres. Visszateres: 1 = visszaigazolva, 0 = hiba, 2 = a Google mar tobbet megkapott (a mutato atallt, ujra kell nezni)
static int menetKuldEgyszer() {
  uint32_t igS = 0; int igH = 0, db = 0; size_t hossz = 0; char s[80];
  auto sorIr = [&](const MenetPont& r) { return snprintf(s, sizeof s, "%lu,%ld,%ld,%d,%u\n", (unsigned long)r.ido, (long)r.la, (long)r.lo, (int)r.mag, (unsigned)r.seb); };
  if (menetBejar([&](const MenetPont& r, uint32_t so, int ve) { if (menetUj(so, ve)) { hossz += sorIr(r); db++; igS = so; igH = ve; } }) < 0) return 0;
  if (!db) { Serial.println("Menet: nincs uj utvonal, nincs mit kuldeni."); return 1; }
  bool ismert = menetKNaplo == menetNaplo; char fej[160];
  int fn = snprintf(fej, sizeof fej, "%s;%08lX;%lu;%d;%lu;%d;%d;%d\n", menetGsKulcs.c_str(), (unsigned long)menetNaplo,
                    (unsigned long)(ismert ? menetKSorsz : 0), ismert ? menetKHely : 0, (unsigned long)igS, igH, db, FW_VERZIO);
  if (fn >= (int)sizeof fej) { Serial.println("Menet: tul hosszu kulcs."); return 0; }
  Serial.printf("Menet: %d pont kuldese a Google-nak (%u bajt)...\n", db, (unsigned)(hossz + fn));

  WiFiClientSecure kl; kl.setCACert(GOOGLE_CA); kl.setTimeout(GH_TIMEOUT);
  NANO.println("L 0 0");
  if (!kl.connect("script.google.com", 443)) { Serial.println("Menet: nem sikerult csatlakozni (vagy hibas tanusitvany)."); return 0; }
  kl.print(String("POST /macros/s/") + menetGsId + "/exec HTTP/1.1\r\nHost: script.google.com\r\nContent-Type: text/plain\r\nConnection: close\r\nContent-Length: " + String((unsigned)(hossz + fn)) + "\r\n\r\n");
  static uint8_t b[1024]; int n = 0; bool jo = true;
  auto kuld = [&](const char* c, int h) {
    for (int i = 0; i < h && jo; i++) { b[n++] = c[i]; if (n == (int)sizeof b) { jo = kl.write(b, n) == (size_t)n; n = 0; } }
  };
  kuld(fej, fn);
  menetBejar([&](const MenetPont& r, uint32_t so, int ve) { if (jo && menetUj(so, ve)) { int h = sorIr(r); kuld(s, h); } });
  if (jo && n) jo = kl.write(b, n) == (size_t)n;
  if (!jo) { Serial.println("Menet: a kuldes megszakadt."); kl.stop(); return 0; }

  // valasz: 302 + Location (az Apps Script ide teszi a szoveget); max. 40 mp, kozben a Nano is kap uzenetet
  String sorB, hely; int kod = 0; unsigned long t0 = millis(), tL = 0; bool vege = false;
  while (!vege && millis() - t0 < 40000) {
    if (millis() - tL >= 200) { tL = millis(); NANO.println("L 0 0"); }
    if (!kl.available()) { if (!kl.connected()) break; delay(5); continue; }
    char c = (char)kl.read();
    if (c != '\n') { if (c != '\r' && sorB.length() < 1500) sorB += c; continue; }
    if (!sorB.length()) vege = true;
    else if (sorB.startsWith("HTTP/")) kod = sorB.substring(9, 12).toInt();
    else { String k = sorB.substring(0, 9); k.toLowerCase(); if (k == "location:") { hely = sorB.substring(9); hely.trim(); } }
    sorB = "";
  }
  kl.stop();
  if (kod != 302 || !hely.startsWith("https://script.googleusercontent.com/")) { Serial.printf("Menet: a Google valasza hibas (%d) - jo a webcim, es 'Barki / Anyone' a hozzaferes?\n", kod); return 0; }
  WiFiClientSecure kl2; kl2.setCACert(GOOGLE_CA); HTTPClient h; h.setTimeout(GH_TIMEOUT); String v;
  if (h.begin(kl2, hely)) { if (h.GET() == 200) v = h.getString(); h.end(); }
  v.trim();
  unsigned long vs = 0; int vh = 0;
  if (sscanf(v.c_str(), "OK %lu %d", &vs, &vh) == 2 && vs == igS && vh == igH) { menetKuldve(igS, igH); Serial.println("Menet: ELKULDVE, a Google visszaigazolta."); return 1; }
  if (sscanf(v.c_str(), "VAN %lu %d", &vs, &vh) == 2 && menetUj(vs, vh) && (vs < igS || (vs == igS && vh <= igH))) { menetKuldve(vs, vh); return 2; }
  Serial.printf("Menet: nincs visszaigazolas (%s) -> kesobb ujra.\n", v.length() ? v.substring(0, 60).c_str() : "ures valasz");
  return 0;
}
bool menetKuld(bool kezi) {
  if (!menetGsId.length()) { if (kezi) Serial.println("Menet: nincs megadva a Google-cim (gs parancs)."); return true; }
  if (WiFi.status() != WL_CONNECTED) { if (kezi) Serial.println("Menet: nincs WiFi ('wifi' parancs)."); return false; }
  menetMent("kuldes elott");
  int e = menetKuldEgyszer();
  if (e != 1) e = menetKuldEgyszer();                              // egy ujraproba; ha ez sem megy, a kovetkezo WiFi-nel
  return e == 1;
}

// ---------------- kiiras ----------------
void menetAllapot() {
  float km = 0; uint32_t e = 0, u = 0; int32_t la = 0, lo = 0; int utak = 0, uj = 0;
  int db = menetBejar([&](const MenetPont& r, uint32_t so, int ve) {
    if (!u || r.ido < u || r.ido - u > MENET_SZUNET_S) utak++;
    else km += tavolsag(la / 1e6, lo / 1e6, r.la / 1e6, r.lo / 1e6) / 1000;
    if (!e) e = r.ido;
    u = r.ido; la = r.la; lo = r.lo; if (menetUj(so, ve)) uj++;
  });
  if (db < 0) { Serial.println("Menet: a terulet nem hasznalhato (nincs meg, vagy a Nano visszaallasi csomagja 80 KB-nal nagyobb)."); return; }
  char a[24] = "-", b[24] = "-"; if (db) { menetIdoSzoveg(e, a, sizeof a); menetIdoSzoveg(u, b, sizeof b); }
  Serial.printf("Menet: %d pont a flashben, %d ut, %.1f km, %s ... %s | elkuldetlen: %d | RAM-ban: %d | elveszett: %lu, irasi hiba: %lu, utolso iras %lu ms | Google: %s | szabad RAM: %lu\n",
                db, utak, km, a, b, uj, menetRamDb, (unsigned long)menetElveszett, (unsigned long)menetIrasHiba,
                (unsigned long)menetIrasMs, menetGsId.length() ? "beallitva" : "NINCS beallitva", (unsigned long)ESP.getFreeHeap());
}
void menetGpx() {                                                   // a teljes naplo GPX-kent a soros monitorra
  menetMent("GPX elott");
  Serial.println("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<gpx version=\"1.1\" creator=\"Tempomat-ESP\" xmlns=\"http://www.topografix.com/GPX/1/1\">");
  uint32_t u = 0; bool nyitva = false; char t[24];
  menetBejar([&](const MenetPont& r, uint32_t, int) {
    menetIdoSzoveg(r.ido, t, sizeof t);
    if (!u || r.ido < u || r.ido - u > MENET_SZUNET_S) {
      if (nyitva) Serial.println("</trkseg></trk>");
      Serial.printf("<trk><name>%s</name><trkseg>\n", t); nyitva = true;
    }
    Serial.printf("<trkpt lat=\"%.6f\" lon=\"%.6f\"><ele>%d</ele><time>%s</time><desc>%d km/h</desc></trkpt>\n", r.la / 1e6, r.lo / 1e6, r.mag, t, r.seb);
    u = r.ido;
  });
  if (nyitva) Serial.println("</trkseg></trk>");
  Serial.println("</gpx>");
}
