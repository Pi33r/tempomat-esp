// =============================================================================
// menetnaplo.h - utvonal rogzitese az ESP sajat memoriajaba + kuldese (ESP_traffipax_24, PROBA)
// Claude (chat), 2026-12-24. A 23-as valtozat helyett (az nem lett kiadva).
// 29 (2026-12-25): allithato pontkoz (5-200 m, alap 70), egyenesben ritkitas, sebesseg- / magassagvaltozasnal pont,
//     2024 elotti idopont nem kerul a naplora, korabbi utak statisztikaja (MenetUtak), tovabbi cimzettek a fejlecben.
// 30 (2026-12-26): a pont az elozo pont ota mert legnagyobb sebesseget viszi (rovid csucsok); a menet kozbeni "megtelt" mentes
//     var, ha kamera van a kozelben; szigorubb e-mail-cim ellenorzes; "Ut kuldese most".
//
// ROGZITES
//   * Egyenesben menetTavM (alap 70 m) -enkent egy pont, de ha az ut 5 m-nel kevesebbet tér el az egyenestol, legfeljebb
//     5-szoros (max. 500 m) kozzel; KANYARBAN surubben: ha az utolso pont ota 15 fokot fordultunk, de legalabb 10 m-enkent.
//     Pont kell akkor is, ha a sebesseg 15 km/h-t vagy a magassag 10 m-t valtozott az utolso pont ota.
//   * Ha a GPS-sebesseg 0 (2 km/h alatt, mert a GPS allva is ugral): egy pont a megallas helyerol.
//   * Ha 3 mp-ig 0, vagy 3 mp-ig nincs GPS-jel: a RAM-ban gyult szakasz a flashbe kerul.
//   * Ha megallas nelkul megtelik a RAM-puffer (512 pont), menet kozben is kiirja.
//   * Ha a terulet megtelt, a LEGREGEBBI 4 KB-os darabot torli, es oda ir tovabb (korkoros).
//
// 38: ha van kulso memoriachip, az utak ODA kerulnek (kulsomem.h), ugyanebben a formatumban; a belso terulet a tartalek.
// HOL (belso): a 128 KB-os SPIFFS-terulet VEGEN 32 KB (37-ig 48 KB). Az elejen a Nano visszaallasi csomagja van (nyersen irva!),
//   ezert ide fajlrendszert tenni TILOS. Ha a visszaallasi csomag 96 KB fole no, a naplo NEM ir (a csomag az elso);
//   37-tol ezt a telefonos oldal kiirja. A 37 a regi, 80 KB-tol kezdodo teruletrol atmenti, amit a csomag meg nem irt felul.
//   37: a szektorok sorrendjet a SORSZAMUK adja (menetSor), nem a helyuk; uj szektornak elobb ures hely kell, csak utana a legregebbi.
//
// FORMATUM ("MTN2"): 4 KB-os szektor = 16 bajt fejlec + 510 x 8 bajtos hely.
//   Pont az elozohoz kepest: 1 hely (8 bajt). Teljes pont (szektor elejen, ujrainditas utan, nagy ugrasnal): 3 hely.
//   Mindkettoben ellenorzo osszeg; serules utan a kovetkezo teljes ponttol olvas tovabb.
//   Kb. 3700 pont fer el (egyenesben kb. 250 km, vegyes uton becsulve 100-170 km).
//
// KULDES: mindig a frissites-ellenorzes UTAN (lasd frissitesKezel), a Bence Google-fiokjaban futo Apps Scriptnek.
//   "gs <webcim>|<kulcs>" egyszer; az NVS-ben van, NEM a (nyilvanos) programban. A Google tanusitvanyat ellenorzi.
//   Csak a Google visszaigazolasa utan szamit elkuldottnek.
// =============================================================================
#pragma once
#include <esp_partition.h>
#include <vector>
#include "google_ca.h"

int            menetTavM     = 70;           // 29: pontok tavolsaga (m); NVS "tel" / "tav", 5-200
const float    MENET_EGYENES_ELT_M = 5.0f;   // 29: ennyinel kevesebbet ter el az egyenestol -> ritkithato
const float    MENET_EGYENES_MAX_M = 500.0f; // 29: ritkitva legfeljebb ennyi a pontkoz
const float    MENET_SEB_VALT = 15.0f;       // 29: km/h-s valtozasnal uj pont
const int      MENET_MAG_VALT = 10;          // 29: m-es magassagvaltozasnal uj pont
const uint32_t MENET_MIN_IDO = 1704067200UL; // 29: 2024-01-01 elotti idopontu pont nem kerul a naplora (2000-es szimulacio / rossz ora)
const float    MENET_KANYAR_M = 10.0f;      // kanyarban legalabb ennyi
const float    MENET_KANYAR_FOK = 15.0f;    // ennyi fordulas utan uj pont
const float    MENET_KANYAR_SEB = 10.0f;    // km/h: ez alatt a GPS-irany bizonytalan
const float    MENET_NULLA   = 2.0f;        // km/h: ez alatt "0"
const float    MENET_INDUL   = 5.0f;        // km/h: az elso pont csak e folott
const uint32_t MENET_ALL_MS  = 3000;        // ennyi "0" (vagy jel nelkul) utan ment
const uint32_t MENET_OFF     = 0x18000;     // 37: a SPIFFS-teruleten belul 96 KB-tol (a 36.1-ig 80 KB: a 82 KB-os Nano-csomag mar belelogott)
const uint32_t MENET_REGI_OFF = 0x14000;    // a 36.1-ig innen indult
const int      MENET_SZEKT   = 8;           // 8 x 4 KB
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

// 25: a telefonos oldal kulon szalon OLVASSA a naplot; a RAM-puffer es az iras zarolva
static SemaphoreHandle_t menetZar = xSemaphoreCreateMutex();
struct MenetZaro { MenetZaro() { xSemaphoreTake(menetZar, portMAX_DELAY); } ~MenetZaro() { xSemaphoreGive(menetZar); } };
// 26: mentes es letoltes ne zavarja egymast. menetMentFut: a flashbe iras tart (a szerver ilyenkor "foglalt"-at mond,
//     az oldalon szurke a gomb). menetOlvasFut: letoltes tart -> a nem surgos mentes var (a pontok a RAM-ban),
//     de legfeljebb MENET_OLVAS_MAX_MS-ig, es csak amig a puffer nincs kozel tele. Pont nem veszhet el.
static volatile bool menetMentFut = false, menetOlvasFut = false; static volatile unsigned long menetOlvasKezd = 0;
static bool menetHalasztva = false;
static uint8_t menetPuf[4096];               // 38: egy szektor; CSAK a loop() szala hasznalja (menetBetolt, menetBejar, menetAtvesz)
static volatile bool jegyKell = true;        // 38: van-e lezart, meg jegyzekbe nem vett ut
const uint32_t MENET_OLVAS_MAX_MS = 30000;   // ennyi utan a letoltest beragadtnak vesszuk
const int      MENET_HALASZT_MAX  = MENET_RAM - 64;
struct MenetMentJel { MenetMentJel() { menetMentFut = true; } ~MenetMentJel() { menetMentFut = false; } };
static MenetPont menetRam[MENET_RAM];
int      menetRamDb = 0;
uint32_t menetUtoljara = 0;                 // 30: az utolso flashbe irt pont ideje (uj ut jelzese a telefonnak)
uint32_t menetElveszett = 0, menetIrasHiba = 0, menetIrasMs = 0;
uint32_t gpsIdo = 0; int gpsMag = 0;        // a nmea() tolti: UTC masodperc (1970-tol), tengerszint feletti m
static bool     menetKesz = false;          // a flash-allapot be van olvasva
static int      menetAkt = -1, menetHely = MENET_HELY;
static uint32_t menetSorsz = 0, menetNaplo = 0;
static uint8_t  menetSor[MENET_SZEKT]; static int menetSorDb = 0; static uint32_t menetElsoSo = 0;   // 37: szektorok a legregebbitol; a legregebbi sorszama
extern uint32_t menetKSorsz, menetKNaplo;    // eddig van elkuldve (lasd lent)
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

// ---------------- 38: hol vannak az utak? ----------------
// menetKulso = true: a kulso memoriachipen (gyuru, sorban), kulonben a belso teruleten (a sorrendet a menetSor adja).
// A sorszam (sorsz) es a naplo azonositoja a ket helyen KOZOS: ha a chip kiesik, a belso naplo a chip utolso sorszama utan
// folytatja, es a kovetkezo indulaskor (vagy sikeres memoriaproba utan) a belso reszek valtoztatas nelkul a chipre kerulnek.
static bool     menetKulso = false;         // az utak a chipre mennek
static uint8_t  menetKulHiba = 0;           // 1: volt chip, de most nem erheto el; 2: van chip, de az utjai nem olvashatok
static int      menetElso = 0, menetSzDb = 0;   // chip: a legregebbi szektor helye, ennyi szektor van hasznalatban
static uint32_t menetKulSo = 0, menetKulNaplo = 0;   // NVS "menet" cs / cn: a chip utolso sorszama es naploja
const int KM_JEGY_SZ = 64, KM_VEDETT_SZ = KM_JEGY_SZ + 16;   // jegyzek + a proba helye

// a belso naplo helye, vagy nullptr, ha nem hasznalhato (a visszaallasi csomag belelogna)
static const esp_partition_t* menetHol() {
  const esp_partition_t* p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, NULL);
  if (!p || p->size < MENET_OFF + (uint32_t)MENET_SZEKT * 4096) return nullptr;
  if (elozoVer && elozoCim == p->address && elozoOff + elozoMeret > MENET_OFF) return nullptr;
  return p;
}
static bool menetVanHely() { return menetKulso || menetHol(); }
static int  tarDb() { return menetKulso ? (int)(kmMeret / 4096) - KM_VEDETT_SZ : MENET_SZEKT; }
static bool tarOlv(int s, uint32_t o, void* b, int n) {
  if (menetKulso) { kmOlvas(s * 4096UL + o, (uint8_t*)b, n); return true; }
  const esp_partition_t* p = menetHol(); return p && esp_partition_read(p, MENET_OFF + s * 4096UL + o, b, n) == ESP_OK;
}
static bool tarIr(int s, uint32_t o, const void* b, int n) {
  if (menetKulso) return kmIr(s * 4096UL + o, (const uint8_t*)b, n);
  const esp_partition_t* p = menetHol(); return p && esp_partition_write(p, MENET_OFF + s * 4096UL + o, b, n) == ESP_OK;
}
static bool tarTorol(int s) {
  if (menetKulso) return kmTorol4(s * 4096UL);
  const esp_partition_t* p = menetHol(); return p && esp_partition_erase_range(p, MENET_OFF + s * 4096UL, 4096) == ESP_OK;
}
static bool menetFejJo(const MenetFej& f) { return f.magic == MENET_MAGIC && f.fordSorsz == ~f.sorsz; }
static bool menetFej(int s, MenetFej& f) { return tarOlv(s, 0, &f, sizeof f) && menetFejJo(f); }
static int  tarSzDb() { return menetKulso ? menetSzDb : menetSorDb; }                        // hany szektor van sorban
static int  tarSz(int k) { return menetKulso ? (menetElso + k) % tarDb() : menetSor[k]; }     // a k. (a legregebbitol)
static int  tarKeres(uint32_t so) {          // az elso olyan sorban, amelynek a sorszama >= so (kihagyott / serult fejlec is lehet kozottuk)
  int a = 0, b = tarSzDb();
  while (a < b) {
    int m = (a + b) / 2, i = m; MenetFej f; while (i < b && !menetFej(tarSz(i), f)) i++;
    if (i == b) b = m; else if (f.sorsz < so) a = i + 1; else b = m;
  }
  return a;
}
static bool menetUres(const void* r, int n) { const uint8_t* b = (const uint8_t*)r; for (int i = 0; i < n; i++) if (b[i] != 0xFF) return false; return true; }

// 37: a belso szektorok sorszam szerint (azonos sorszambol csak egy szamit)
static void menetRendez() {
  uint32_t so[MENET_SZEKT]; MenetFej f; menetSorDb = 0;
  for (int s = 0; s < MENET_SZEKT; s++) {
    if (!menetFej(s, f)) continue;
    int i = menetSorDb; while (i > 0 && so[i - 1] > f.sorsz) i--;
    if (i > 0 && so[i - 1] == f.sorsz) continue;
    for (int j = menetSorDb; j > i; j--) { so[j] = so[j - 1]; menetSor[j] = menetSor[j - 1]; }
    so[i] = f.sorsz; menetSor[i] = s; menetSorDb++;
  }
  menetElsoSo = menetSorDb ? so[0] : 0;
}
static int menetSzabad() {                                 // hova irhatunk uj szektort
  if (menetKulso) return menetAkt < 0 ? 0 : (menetAkt + 1) % tarDb();                          // chip: korben, mindig a kovetkezo
  for (int s = 0; s < MENET_SZEKT; s++) { bool van = false; for (int i = 0; i < menetSorDb; i++) if (menetSor[i] == s) van = true; if (!van) return s; }
  return menetSor[0];                                      // belso: ures hely, vagy ha nincs, a legregebbi
}
static void menetElsoKeres() {                             // chip: a legregebbi ep szektor es a darabszam (menetAkt utan korben az elso ep)
  int db = tarDb(); MenetFej f;
  for (int k = 1; k <= db; k++) { int s = (menetAkt + k) % db; if (menetFej(s, f)) { menetElso = s; menetElsoSo = f.sorsz; menetSzDb = db - k + 1; return; } }
  menetElso = menetAkt; menetElsoSo = menetSorsz; menetSzDb = 1;
}
// 37: a regi (80 KB-tol kezdodo) terulet elso 16 KB-jabol az uj teruletre menti, amit a Nano-csomag nem irt felul.
// Tapkieses kozben is biztonsagos: a masolat fejlece (sorszama) kerul be utoljara, a regi peldany csak utana torlodik.
static void menetElsoKeresGyors() {                         // uj szektor nyitasa utan: csak akkor lep, ha a legregebbi helyere irtunk
  int db = tarDb(); MenetFej f; int u = (menetAkt - menetElso + db) % db;
  if (u) { menetSzDb = u + 1; return; }
  for (int k = 1; k < db; k++) { int e = (menetElso + k) % db; if (menetFej(e, f)) { menetElso = e; menetElsoSo = f.sorsz; menetSzDb = db - k + 1; return; } }
  menetElsoSo = menetSorsz; menetSzDb = 1;
}
static void menetAtment(const esp_partition_t* p) {
  uint32_t r = MENET_REGI_OFF; if (elozoVer && elozoCim == p->address && elozoOff + elozoMeret > r) r = (elozoOff + elozoMeret + 4095) & ~4095UL;
  static uint8_t b[256], e[256]; int at = 0, el = 0;
  while (true) {
    uint32_t hol = 0; MenetFej f, g;                       // a legujabb meg at nem mentett regi szektor
    for (uint32_t c = r; c < MENET_OFF; c += 4096)
      if (esp_partition_read(p, c, &f, sizeof f) == ESP_OK && f.magic == MENET_MAGIC && f.fordSorsz == ~f.sorsz && (!hol || f.sorsz > g.sorsz)) { hol = c; g = f; }
    if (!hol) break;
    menetRendez(); bool megvan = false; MenetFej h;
    for (int i = 0; i < menetSorDb; i++) if (menetFej(menetSor[i], h) && h.sorsz == g.sorsz) megvan = true;
    if (!megvan && (menetSorDb < MENET_SZEKT || g.sorsz > menetElsoSo)) {
      uint32_t cel = MENET_OFF + menetSzabad() * 4096UL; NANO.println("L 0 0");
      bool jo = esp_partition_erase_range(p, cel, 4096) == ESP_OK;
      for (uint32_t o = 0; o < 4096 && jo; o += 256) {
        jo = esp_partition_read(p, hol + o, b, 256) == ESP_OK; int k = o ? 0 : (int)sizeof(MenetFej);
        jo = jo && esp_partition_write(p, cel + o + k, b + k, 256 - k) == ESP_OK && esp_partition_read(p, cel + o + k, e + k, 256 - k) == ESP_OK && !memcmp(b + k, e + k, 256 - k);
      }
      if (!jo || esp_partition_write(p, cel, &g, sizeof g) != ESP_OK) { menetIrasHiba++; Serial.println("Menet: a regi utak atmentese nem sikerult, a kovetkezo indulaskor ujra."); break; }
      at++;
    } else if (!megvan) el++;
    if (esp_partition_erase_range(p, hol, 4096) != ESP_OK) break;
  }
  if (at || el) Serial.printf("Menet: a regi teruletrol %d darab atmentve, %d (a legregebbi) nem fert el.\n", at, el);
}
static void menetBetolt() {                               // hol tartunk? (legnagyobb sorszamu szektor, utolso foglalt hely)
  menetAkt = -1; menetSorsz = 0; menetHely = MENET_HELY; menetAlapJo = false; menetElsoSo = 0; menetSzDb = menetSorDb = 0; MenetFej f;
  if (menetKulso) {
    for (int s = 0, db = tarDb(); s < db; s++) if (menetFej(s, f) && f.sorsz > menetSorsz) { menetSorsz = f.sorsz; menetNaplo = f.naplo; menetAkt = s; }
    if (menetAkt >= 0) menetElsoKeres();
  } else {
    const esp_partition_t* p = menetHol(); if (!p) { menetKesz = false; return; }
    menetAtment(p); menetRendez();                         // 37
    if (menetSorDb && menetFej(menetSor[menetSorDb - 1], f)) { menetSorsz = f.sorsz; menetNaplo = f.naplo; menetAkt = menetSor[menetSorDb - 1]; }
  }
  if (menetAkt >= 0) {
    uint8_t* t = menetPuf; tarOlv(menetAkt, 0, t, 4096); int i = MENET_HELY;
    while (i > 0 && menetUres(t + 16 + (i - 1) * 8, 8)) i--;
    menetHely = i;
  } else menetNaplo = menetKulNaplo ? menetKulNaplo : esp_random();   // uj naplo (38: ha volt mar chip, annak az azonositojaval)
  menetKesz = true;
}
static void menetKulJegyez() {                            // 38: a chip utolso sorszama az NVS-be (szektoronkent egyszer)
  if (menetKulSo == menetSorsz && menetKulNaplo == menetNaplo) return;
  menetKulSo = menetSorsz; menetKulNaplo = menetNaplo;
  Preferences p; p.begin("menet", false); p.putUInt("cs", menetKulSo); p.putUInt("cn", menetKulNaplo); p.end();
}
static bool menetUjSzektor() {                            // uj szektor nyitasa (ha tele van, a legregebbi helyen)
  int s = menetSzabad(); uint32_t uj = menetSorsz + 1;
  if (menetKNaplo == menetNaplo && menetKSorsz >= uj) uj = menetKSorsz + 1;   // 37: ha a legujabb szektor elveszett, az uj pontok ne szamitsanak mar elkuldottnek
  if (menetKulNaplo == menetNaplo && menetKulSo >= uj) uj = menetKulSo + 1;    // 38: a chip kiesese utan a belso naplo innen folytatja
  MenetFej f = { MENET_MAGIC, uj, ~uj, menetNaplo };
  if (!tarTorol(s) || !tarIr(s, 0, &f, sizeof f)) return false;
  bool elso = menetAkt < 0; menetAkt = s; menetSorsz = uj; menetHely = 0; menetAlapJo = false;
  if (!menetKulso) menetRendez();
  else { if (elso) { menetElso = s; menetElsoSo = uj; menetSzDb = 1; } else menetElsoKeresGyors(); menetKulJegyez(); }
  return true;
}
// 38: a chip nem erheto el (menetZar alatt hivando): innentol a belso memoriaba megy minden, a kovetkezo indulasig / sikeres probaig
static void menetKulsoKi(const char* ok) {
  if (!menetKulso) return;
  menetKulso = false; menetKulHiba = 1; menetIrasHiba++; menetBetolt();
  Serial.printf("Menet: a KULSO MEMORIA kiesett (%s) -> az utak a belso memoriaba kerulnek.\n", ok);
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
static void menetFuggKi();                                  // 29: a ritkitashoz fuggoben tartott pont kiirasa a RAM-ba
// a RAM-ban levo pontok kiirasa. Visszateres: true = minden kiirva
bool menetMent(const char* miert, bool kotelezo = true) {    // 26: kotelezo = false: letoltes alatt varhat
  menetFuggKi();                                            // 29: a fuggo pont ne vesszen el (a zar elott, a menetPont is zarol)
  if (!menetRamDb) { menetHalasztva = false; return true; }
  if (!kotelezo && menetOlvasFut && millis() - menetOlvasKezd < MENET_OLVAS_MAX_MS && menetRamDb < MENET_HALASZT_MAX) {
    if (!menetHalasztva) Serial.printf("Menet: a mentes (%s) var, mert letoltes fut (%d pont a RAM-ban).\n", miert, menetRamDb);
    menetHalasztva = true; return false;
  }
  menetHalasztva = false;
  MenetMentJel jel;                                       // 26
  MenetZaro zar;                                          // 25
  if (!menetRamDb) return true;
  if (menetKulso && !kmEl()) menetKulsoKi("nem valaszol");     // 38
  if (!menetVanHely()) { menetKesz = false; return false; }
  if (!menetKesz) menetBetolt();
  uint32_t t0 = millis(); int i = 0, hib = 0; bool jo = true;
  while (i < menetRamDb && jo) {
    if (menetHely > MENET_HELY - 3 && !menetUjSzektor()) {
      menetHely = MENET_HELY; menetAlapJo = false;
      if (!menetKulso) { jo = false; break; }
      if (++hib >= 2) { menetKulsoKi("nem irhato"); hib = 0; if (!menetVanHely()) { menetKesz = false; jo = false; } }
      continue;
    }
    static uint8_t b[256]; int n = 0, k = 0;               // egyszerre legfeljebb 256 bajt
    uint32_t elozo = menetAlapJo ? menetAlap.ido : menetUtoljara;
    while (i + k < menetRamDb && n + 24 <= (int)sizeof b && menetHely + n / 8 <= MENET_HELY - 3) {
      if (elozo && (menetRam[i + k].ido < elozo || menetRam[i + k].ido - elozo > 3UL * 3600)) jegyKell = true;   // 38: uj ut kezdodik, az elozo a jegyzekbe mehet
      elozo = menetRam[i + k].ido;
      n += 8 * menetCsomagol(menetRam[i + k], b + n);
      menetAlap = menetRam[i + k]; menetAlapJo = true; k++;
    }
    if (!tarIr(menetAkt, 16 + menetHely * 8UL, b, n)) {
      menetHely = MENET_HELY; menetAlapJo = false; menetIrasHiba++;
      if (!menetKulso) { jo = false; break; }
      if (++hib >= 2) { menetKulsoKi("nem irhato"); hib = 0; if (!menetVanHely()) { menetKesz = false; jo = false; } }   // 38: uj szektorban ujra, aztan a belso memoriaban
      continue;
    }
    hib = 0; menetHely += n / 8; i += k; menetUtoljara = menetAlap.ido;
  }
  if (i) { memmove(menetRam, menetRam + i, (menetRamDb - i) * sizeof(MenetPont)); menetRamDb -= i; }
  menetIrasMs = millis() - t0; if (!jo) menetIrasHiba++;
  Serial.printf("Menet: %d pont mentve (%s), %lu ms%s\n", i, miert, (unsigned long)menetIrasMs, jo ? "" : " - IRASI HIBA");
  return jo;
}

static bool menetVan = false; static double menetLa, menetLo; static float menetIr = 0;   // az utolso rogzitett pont
static uint8_t menetUtSeb = 0; static int16_t menetUtMag = 0;                              // 29: ennek sebessege / magassaga
// 30: az elozo rogzitett pont ota mert legnagyobb sebesseg (3 egymas utani meresbol a legkisebb, hogy egy GPS-ugras ne szamitson)
static float menetCsucs = 0, menetCsE[3] = { 0, 0, 0 };
static void menetCsucsLep(float kmh) {
  menetCsE[0] = menetCsE[1]; menetCsE[1] = menetCsE[2]; menetCsE[2] = kmh;
  float k = fminf(menetCsE[0], fminf(menetCsE[1], menetCsE[2])); if (k > menetCsucs) menetCsucs = k;
}
static void menetPont(double la, double lo, float kmh, float ir, uint32_t ido, int mag, float csucs = -1) {
  MenetZaro zar;                                          // 25
  if (csucs < 0) { csucs = menetCsucs; menetCsucs = 0; }  // 30
  if (kmh <= 0 && menetRamDb && csucs > menetRam[menetRamDb - 1].seb && menetRam[menetRamDb - 1].seb) menetRam[menetRamDb - 1].seb = csucs > 255 ? 255 : (uint8_t)(csucs + 0.5f);   // megallas: a 0 marad 0, a csucs az elozo pontra kerul
  if (menetRamDb >= MENET_RAM) { menetElveszett++; return; }
  MenetPont& r = menetRam[menetRamDb++];
  r.ido = ido; r.la = (int32_t)lround(la * 1e6); r.lo = (int32_t)lround(lo * 1e6); r.mag = (int16_t)mag;
  float s = kmh > 0 && csucs > kmh ? csucs : kmh;          // 30
  r.seb = s > 255 ? 255 : (uint8_t)(s + 0.5f);
  menetVan = true; menetLa = la; menetLo = lo; menetIr = ir; menetUtSeb = kmh > 255 ? 255 : (uint8_t)(kmh + 0.5f); menetUtMag = r.mag;
}
// 29: ritkitas egyenesben. Fuggoben tartott pontok: a legutobbi jelolt (menetFugg) es legfeljebb 4 korabbi (menetFuggKoz);
// a jeloltek legalabb menetTavM-re vannak egymastol. Rogzitett pont akkor lesz, ha a kovetkezo jelolt mar nem esik egy
// egyenesbe (5 m-nel tobbet ter el), vagy tul messze lenne (5 x menetTavM, legfeljebb 500 m), vagy kanyar / valtozas / megallas jon.
struct MenetJelolt { double la, lo; float kmh, ir; uint32_t ido; int16_t mag; float csucs; };
static bool menetFuggVan = false; static MenetJelolt menetFugg, menetFuggKoz[4]; static int menetFuggKozDb = 0;
static void menetFuggKi() {
  if (!menetFuggVan) return;
  MenetJelolt v = menetFugg; menetFuggVan = false; menetFuggKozDb = 0;
  menetPont(v.la, v.lo, v.kmh, v.ir, v.ido, v.mag, v.csucs);
}
static float menetElteres(double la0, double lo0, double la1, double lo1, double la, double lo) {   // a (la,lo) pont tavolsaga a 0->1 egyenestol, m
  double k = cos(la0 * M_PI / 180.0) * 111195.0, x1 = (lo1 - lo0) * k, y1 = (la1 - la0) * 111195.0, x = (lo - lo0) * k, y = (la - la0) * 111195.0;
  double h = sqrt(x1 * x1 + y1 * y1); if (h < 1.0) return sqrt(x * x + y * y);
  return (float)(fabs(x * y1 - y * x1) / h);
}
static void menetEgyenes(double la, double lo, float kmh, float ir, uint32_t ido, int mag) {
  double fLa = menetFuggVan ? menetFugg.la : menetLa, fLo = menetFuggVan ? menetFugg.lo : menetLo;
  if (tavolsag(fLa, fLo, la, lo) < (float)menetTavM) return;
  MenetJelolt c = { la, lo, kmh, ir, ido, (int16_t)mag, menetCsucs }; menetCsucs = 0;   // 30
  if (!menetFuggVan) { menetFugg = c; menetFuggVan = true; menetFuggKozDb = 0; return; }
  float lim = (float)menetTavM * 5.0f; if (lim > MENET_EGYENES_MAX_M) lim = MENET_EGYENES_MAX_M;
  bool egyenes = tavolsag(menetLa, menetLo, la, lo) <= lim && menetFuggKozDb < 4;
  if (egyenes) {
    float e = menetElteres(menetLa, menetLo, la, lo, menetFugg.la, menetFugg.lo);
    for (int i = 0; i < menetFuggKozDb; i++) { float f = menetElteres(menetLa, menetLo, la, lo, menetFuggKoz[i].la, menetFuggKoz[i].lo); if (f > e) e = f; }
    egyenes = e < MENET_EGYENES_ELT_M;
  }
  if (egyenes) { if (menetFugg.csucs > c.csucs) c.csucs = menetFugg.csucs; menetFuggKoz[menetFuggKozDb++] = menetFugg; menetFugg = c; }
  else { menetFuggKi(); menetFugg = c; menetFuggVan = true; menetFuggKozDb = 0; }       // a fuggo pont rogzul, c az uj jelolt
}
// 200 ms-onkent hivjuk. van = friss GPS-pozicio
void menetLepes(bool van, double la, double lo, float kmh, float ir, uint32_t ido) {
  static uint32_t tNulla = 0; static bool all = false, mentve = false;
  uint32_t m = millis();
  if (van && ido >= MENET_MIN_IDO) {                                // 29: ervenytelen (2024 elotti) idovel nem rogzit
    bool nulla = kmh < MENET_NULLA; int mag = gpsMag; menetCsucsLep(kmh);
    float d = menetVan ? tavolsag(menetLa, menetLo, la, lo) : 0;
    if (!menetVan) { if (kmh >= MENET_INDUL) menetPont(la, lo, kmh, ir, ido, mag); }
    else {
      float kmin = (float)menetTavM < MENET_KANYAR_M ? (float)menetTavM : MENET_KANYAR_M;   // 10 m alatti beallitasnal a beallitott tavolsag
      bool kanyar = d >= kmin && kmh >= MENET_KANYAR_SEB && szogKul(ir, menetIr) >= MENET_KANYAR_FOK;
      bool valt = !nulla && d >= kmin && (fabsf(kmh - menetUtSeb) >= MENET_SEB_VALT || abs(mag - menetUtMag) >= MENET_MAG_VALT);
      if (nulla && !all && d >= 10) { menetFuggKi(); menetPont(la, lo, 0, ir, ido, mag); }
      else if (kanyar || valt) { menetFuggKi(); menetPont(la, lo, nulla ? 0 : kmh, ir, ido, mag); }
      else if (!nulla) menetEgyenes(la, lo, kmh, ir, ido, mag);
    }
    if (!nulla) { all = false; mentve = false; }
    else if (!all) { all = true; mentve = false; tNulla = m; }
  } else if (!all) { all = true; mentve = false; tNulla = m; }     // nincs jel: ugyanugy 3 mp utan ment
  if (all && !mentve && m - tNulla >= MENET_ALL_MS) { mentve = true; menetMent(van ? "allunk" : "nincs GPS-jel", false); }
  if (menetRamDb >= MENET_RAM - 24 && (aktKamera < 0 || menetRamDb >= MENET_RAM - 6)) {                              // megallas nelkul megtelt: menet kozben is
    static uint32_t tProba = 0; if (!tProba || m - tProba > 10000) { tProba = m; menetMent("megtelt a RAM-puffer", false); }
  }
  if (menetHalasztva) menetMent("halasztott", false);           // 26: a letoltes vege (vagy idokorlat) utan
}

// 25: egy szektor (fejlec utani) tartalma -> pontok; f(pont, a pont VEGE a szektorban) false = eleg
template <class F> bool menetSzektor(const uint8_t* b, int vege, F f) {
  MenetPont r = {}; bool jo = false; int i = 0;
  while (i < vege) {
    MenetKul d; memcpy(&d, b + i * 8, 8);
    if (d.dla == MENET_TELJES && i + 3 <= vege) {
      MenetTel t; memcpy(&t, b + i * 8, 24);
      if (menetEll(&t, 23) == t.ell) { r = { t.ido, t.la, t.lo, t.mag, t.seb }; jo = true; i += 3; if (r.ido >= MENET_MIN_IDO && !f(r, i)) return false; continue; }
    } else if (jo && !menetUres(&d, 8) && menetEll(&d, 7) == d.ell) {
      r.la += d.dla; r.lo += d.dlo; r.ido += d.dt; r.mag += d.dmag; r.seb = d.seb; i++; if (r.ido >= MENET_MIN_IDO && !f(r, i)) return false; continue;
    }
    jo = false; i++;                                       // serult / ures hely: a kovetkezo teljes pontig kihagyjuk
  }
  return true;
}

// a loop() szalarol: vegigmegy a tarolt pontokon idorendben, a (so0, he0) hely UTAN kezdve.
// f(pont, szektor-sorszam, a pont VEGE a szektorban) false = eleg. Visszateres: pontok szama, -1 = nem elerheto
template <class F> int menetBejar(F f, uint32_t so0 = 0, int he0 = 0) {
  if (!menetVanHely()) return -1;
  if (!menetKesz) menetBetolt();
  if (menetAkt < 0) return 0;
  uint8_t* b = menetPuf; int db = 0; uint32_t elozoSor = 0; unsigned long tL = millis(); bool megy = true;
  for (int k = so0 ? tarKeres(so0) : 0; k < tarSzDb() && megy; k++) {
    if (millis() - tL >= 200) { tL = millis(); NANO.println("L 0 0"); }   // a Nano kozben is kapjon uzenetet
    int s = tarSz(k); MenetFej h; if (!tarOlv(s, 0, b, 4096)) break;
    memcpy(&h, b, sizeof h); if (!menetFejJo(h) || h.sorsz <= elozoSor) continue;
    elozoSor = h.sorsz;
    megy = menetSzektor(b + 16, s == menetAkt ? menetHely : MENET_HELY, [&](const MenetPont& r, int i) { if (h.sorsz == so0 && i <= he0) return true; db++; return (bool)f(r, h.sorsz, i); });
  }
  return db;
}

// 25: barmelyik szalrol (weboldal): a tarolt + a meg RAM-ban levo pontokon, a (so0, he0) hely UTAN; f(pont, sorsz, vege) false = eleg.
// A RAM-pontok sorszama 0xFFFFFFFF. Szektoronkent masol, a zar csak addig all. false = a naplo most nem elerheto.
template <class F> bool menetOlvas(F f, uint32_t so0 = 0, int he0 = 0) {
  uint8_t* b = (uint8_t*)malloc(4096); if (!b) return false;
  MenetPont* ram = nullptr; int ramDb = 0, akt = -1, hely = 0, k = 0, db = 0; uint8_t sr[MENET_SZEKT]; int elso = 0; uint32_t sorsz = 0; bool jo, kulso = false;
  { MenetZaro zar;
    jo = menetKesz && menetVanHely() && (!menetKulso || kmEl());
    if (jo) {
      akt = menetAkt; hely = menetHely; ramDb = menetRamDb; sorsz = menetSorsz; kulso = menetKulso; memcpy(sr, menetSor, sizeof sr); elso = menetElso;
      db = akt < 0 ? 0 : tarSzDb(); if (db && so0) k = tarKeres(so0);
      if (ramDb) { ram = (MenetPont*)malloc(ramDb * sizeof(MenetPont)); if (ram) memcpy(ram, menetRam, ramDb * sizeof(MenetPont)); else jo = false; }
    }
  }
  if (!jo) { free(b); return false; }
  uint32_t ig = ramDb ? ram[0].ido : 0xFFFFFFFFUL, elozoSor = 0; bool megy = true;   // ha kozben kiirta a RAM-ot, ne jojjon ketszer
  for (; k < db && megy; k++) {
    MenetFej h; bool e; int s;
    { MenetZaro zar; if (menetKulso != kulso) { free(ram); free(b); return false; } s = kulso ? (elso + k) % tarDb() : sr[k]; e = tarOlv(s, 0, b, 4096); }
    memcpy(&h, b, sizeof h);
    if (!e || !menetFejJo(h) || h.sorsz <= elozoSor || h.sorsz > sorsz) continue;   // 26: a pillanatkep utan nyitott szektor kimarad
    elozoSor = h.sorsz;
    megy = menetSzektor(b + 16, s == akt ? hely : MENET_HELY, [&](const MenetPont& r, int i) { return r.ido >= ig || (h.sorsz == so0 && i <= he0) ? true : (bool)f(r, h.sorsz, i); });
  }
  for (int i = 0; i < ramDb && megy; i++) megy = ram[i].ido < MENET_MIN_IDO ? true : f(ram[i], 0xFFFFFFFFUL, i + 1);
  free(ram); free(b); return true;
}
// ---------------- 27: legrovidebb ut ----------------
// A csuszkanal (1-400 km) rovidebb ut nem szamit utnak: nem kuldi el, a telefonos oldal sem mutatja / tolti le.
// A pontjai ettol meg a flashbe kerulnek (elore nem tudhato, milyen hosszu lesz), de "elkuldetlenek" maradnak.
// Egy utnak szamit, ami kozben nincs 3 oranal hosszabb szunet (tankolas, ebed nem vagja ketté).
int menetMinKm = 1;                                         // km; NVS "tel" / "mkm"
const uint32_t MENET_EGYBEN_S = 3UL * 3600;
const float    MENET_UJ_KM = 1.0f;                          // az elkuldetlen resz is legalabb ennyi (hazaeres utani arrebballas ne menjen kulon)
// ---------------- 29: korabbi utak (statisztika) ----------------
// 5 pontos atlag + 5 m-es kuszob, pontosan mint a Google-programban (osszesit_); folyamatosan szamol, nem tarolja a pontokat.
struct MenetMagas {
  int16_t v[5]; int n = 0, kesz = 0; bool van = false; float a = 0, fel = 0, le = 0, mn = 1e9f, mx = -1e9f;
  void fin(int i, int hi) {
    int lo = i - 2 < 0 ? 0 : i - 2; if (hi > i + 2) hi = i + 2;
    float s = 0; int c = 0; for (int k = lo; k <= hi; k++) { s += v[k % 5]; c++; }
    float m = s / c; if (m < mn) mn = m; if (m > mx) mx = m;
    if (!van) { a = m; van = true; } else if (m - a >= 5) { fel += m - a; a = m; } else if (a - m >= 5) { le += a - m; a = m; }
    kesz = i + 1;
  }
  void be(int m) { v[n % 5] = (int16_t)m; n++; if (n >= 3) fin(n - 3, n - 1); }
  void vege() { for (int i = kesz; i < n; i++) fin(i, n - 1); }
};
// 38: egy ut adatai; igy kerul a jegyzekbe is. kSo / kHe: az elso pont helye (sorsz, a pont VEGE), vSo / vHe: az utolsoe
struct __attribute__((packed)) MenetUt {
  uint32_t e, u, mt, kSo, vSo; float km; int16_t fel, le, mn, mx; uint16_t kHe, vHe; uint8_t max, jelzo; uint16_t ell;   // jelzo: 1 = az eleje mar rogziteskor hianyzott
};
static_assert(sizeof(MenetUt) == 40, "menetnaplo: jegyzek merete");
// pontokbol utak. pont(): true = az elozo ut lezarult, es a "kesz"-ben van (a mostani pont mar az uj ute)
struct MenetGyujto {
  MenetUt a, kesz; MenetMagas m; bool van = false, elejeHianyzik; uint32_t u = 0; int32_t la = 0, lo = 0; uint8_t sebE = 0;
  MenetGyujto(bool hiany) : elejeHianyzik(hiany) {}
  bool pont(const MenetPont& r, uint32_t so, int he) {
    bool lezart = false;
    if (van && (r.ido < u || r.ido - u > MENET_EGYBEN_S)) lezart = zar();
    if (!van) { van = true; memset(&a, 0, sizeof a); a.e = r.ido; a.kSo = so; a.kHe = he; a.jelzo = elejeHianyzik ? 1 : 0; elejeHianyzik = false; m = MenetMagas(); }
    else { uint32_t d = r.ido - u; if (d <= MENET_SZUNET_S) { a.km += tavolsag(la / 1e6, lo / 1e6, r.la / 1e6, r.lo / 1e6) / 1000; if (r.seb > 0 || sebE > 0) a.mt += d; } }
    if (r.seb > a.max) a.max = r.seb;
    m.be(r.mag); u = r.ido; la = r.la; lo = r.lo; sebE = r.seb; a.u = u; a.vSo = so; a.vHe = he;
    return lezart;
  }
  bool zar() {
    if (!van) return false;
    m.vege(); a.fel = lroundf(m.fel); a.le = lroundf(m.le); a.mn = lroundf(m.mn); a.mx = lroundf(m.mx); kesz = a; van = false; return true;
  }
};
// eleg hosszu-e. Ha az elejet mar felulirta a naplo, a maradek 100 km eleg
static bool menetUtCsonka(const MenetUt& x) { return (x.jelzo & 1) || x.kSo < menetElsoSo; }
static bool menetUtJo(const MenetUt& x) { float h = menetMinKm; if (h > 100 && menetUtCsonka(x)) h = 100; return x.km >= h; }

// ---------------- 38: az utak jegyzeke (csak a chipen) ----------------
// A lezart utak adatai, 40 bajt / ut, korben irt 4 KB-os szektorokban. A pontokbol barmikor ujra eloallithato; ha hianyzik,
// a jegyLep() utankent ujraepiti. A meg le nem zart (utolso) ut soha nincs benne: azt mindig a pontokbol szamoljuk.
const uint32_t JEGY_MAGIC = 0x3143474AUL;                  // "JGC1"
const int JEGY_DB = (4096 - 16) / 40;
static int jegyAkt = -1, jegyHely = JEGY_DB; static uint32_t jegySorsz = 0, jegyVSo = 0; static int jegyVHe = 0;   // iras helye; eddig van feldolgozva
static uint32_t jegyCim(int s) { return ((uint32_t)tarDb() + s) * 4096UL; }
static uint16_t jegyEll(const MenetUt& x) { uint16_t c = 0xA55A; const uint8_t* b = (const uint8_t*)&x; for (int i = 0; i < 38; i++) { c ^= (uint16_t)b[i] << 8; for (int k = 0; k < 8; k++) c = c & 0x8000 ? c << 1 ^ 0x1021 : c << 1; } return c; }
static bool jegyFej(int s, MenetFej& f) { kmOlvas(jegyCim(s), (uint8_t*)&f, sizeof f); return f.magic == JEGY_MAGIC && f.fordSorsz == ~f.sorsz && f.naplo == menetNaplo; }
static void jegyBetolt() {
  jegyAkt = -1; jegyHely = JEGY_DB; jegySorsz = jegyVSo = 0; jegyVHe = 0; MenetFej f; MenetUt x; int regi = -1;
  if (!menetKulso) return;
  for (int s = 0; s < KM_JEGY_SZ; s++) if (jegyFej(s, f) && f.sorsz > jegySorsz) { regi = jegyAkt; jegySorsz = f.sorsz; jegyAkt = s; }
  if (jegyAkt < 0) return;
  (void)regi;
  for (int k = 0; k < 2 && !jegyVSo; k++) {                // az utolso ep bejegyzes (friss, meg ures szektornal az elozobol)
    int s = (jegyAkt - k + KM_JEGY_SZ) % KM_JEGY_SZ; if (k && !(jegyFej(s, f) && f.sorsz + 1 == jegySorsz)) break;
    for (int i = JEGY_DB - 1; i >= 0; i--) {
      kmOlvas(jegyCim(s) + 16 + i * 40, (uint8_t*)&x, 40); bool ures = menetUres(&x, 40);
      if (!k && ures) { jegyHely = i; continue; }
      if (!ures && x.ell == jegyEll(x)) { jegyVSo = x.vSo; jegyVHe = x.vHe; break; }
    }
  }
}
static bool jegyIr(MenetUt x) {                            // menetZar alatt
  x.ell = jegyEll(x);
  for (int prob = 0; prob < 3; prob++) {
    if (jegyHely >= JEGY_DB) {
      int s = (jegyAkt + 1) % KM_JEGY_SZ; MenetFej f = { JEGY_MAGIC, jegySorsz + 1, ~(jegySorsz + 1), menetNaplo };
      if (!kmTorol4(jegyCim(s)) || !kmIr(jegyCim(s), (const uint8_t*)&f, sizeof f)) continue;
      jegyAkt = s; jegySorsz++; jegyHely = 0;
    }
    if (kmIr(jegyCim(jegyAkt) + 16 + jegyHely * 40, (const uint8_t*)&x, 40)) { jegyHely++; jegyVSo = x.vSo; jegyVHe = x.vHe; return true; }
    jegyHely = JEGY_DB;                                    // hibas hely: uj szektorban ujra
  }
  return false;
}
static int jegyHatra() { return menetAkt < 0 ? 0 : tarSzDb() - (jegyVSo ? tarKeres(jegyVSo) : 0); }   // hany szektort kell meg a pontokbol szamolni
// a loop()-bol: hivasonkent legfeljebb EGY lezart utat vesz fel (egy ut hossza szabja meg az idejet)
void jegyLep() {
  if (!jegyKell || !menetKulso || !menetKesz) return;
  if (!kmEl()) return;
  MenetGyujto g(!jegyVSo && menetElsoSo > 1); bool lezart = false;
  if (menetBejar([&](const MenetPont& r, uint32_t so, int he) { lezart = g.pont(r, so, he); return !lezart; }, jegyVSo, jegyVHe) < 0) return;
  if (!lezart) { jegyKell = false; if (!menetUtoljara && g.van) menetUtoljara = g.u; return; }
  MenetZaro zar; if (!menetKulso) return;
  if (!jegyIr(g.kesz)) { jegyKell = false; Serial.println("Menet: a jegyzek nem irhato, az utak listaja lassabb lesz."); }
}
// barmelyik szalrol: minden ut, a legregebbitol; f(MenetUt, lezart) false = eleg. false = most nem elerheto (vagy epp epul a jegyzek)
template <class F> bool menetUtak(F f) {
  int akt = -1, hely = 0, vhe = 0; uint32_t sorsz = 0, vso = 0, naplo = 0, elsoSo = 0; bool megy = true;
  { MenetZaro zar; if (!menetKesz || !menetVanHely()) return false; elsoSo = menetElsoSo;
    if (menetKulso) { if (!kmEl() || jegyHatra() > 64) return false; akt = jegyAkt; hely = jegyHely; sorsz = jegySorsz; vso = jegyVSo; vhe = jegyVHe; naplo = menetNaplo; } }
  if (akt >= 0) {
    uint8_t* b = (uint8_t*)malloc(4096); if (!b) return false;
    for (int k = 1; k <= KM_JEGY_SZ && megy; k++) {
      int s = (akt + k) % KM_JEGY_SZ; MenetFej h;
      { MenetZaro zar; if (!menetKulso) { free(b); return false; } kmOlvas(jegyCim(s), (uint8_t*)&h, sizeof h);
        if (h.magic != JEGY_MAGIC || h.fordSorsz != ~h.sorsz || h.naplo != naplo || h.sorsz > sorsz || h.sorsz + KM_JEGY_SZ <= sorsz) continue;
        kmOlvas(jegyCim(s), b, 4096); }
      for (int i = 0, n = s == akt ? hely : JEGY_DB; i < n && megy; i++) { MenetUt x; memcpy(&x, b + 16 + i * 40, 40); if (x.ell == jegyEll(x) && x.vSo >= elsoSo) megy = f(x, true); }
    }
    free(b);
  }
  if (!megy) return true;
  MenetGyujto* g = new MenetGyujto(!vso && elsoSo > 1); if (!g) return false;
  bool jo = menetOlvas([&](const MenetPont& p, uint32_t so, int he) { if (g->pont(p, so, he)) megy = f(g->kesz, true); return megy; }, vso, vhe);
  if (jo && megy && g->zar()) f(g->kesz, false);
  delete g; return jo;
}
int menetTele() {                                          // a naplo telitettsege (%)
  if (menetAkt < 0) return 0;
  return (int)((int64_t)((tarSzDb() - 1) * MENET_HELY + menetHely) * 100 / ((int64_t)tarDb() * MENET_HELY));
}

// ---------------- 38: a chip hasznalatba vetele ----------------
// Indulaskor, es ha a chip kozben megjon (sikeres memoriaproba). A belso memoriaban levo szektorokat a chipre teszi:
// masol, visszaolvas, es csak utana torli a belsot. Tapkieses utan a kovetkezo indulas folytatja.
static bool menetAtvesz() {                                // menetZar alatt; elotte menetKulso = true es betoltve
  const esp_partition_t* p = menetHol(); if (!p) return true;
  menetAtment(p);
  uint8_t* b = menetPuf; uint8_t c[256]; int db = 0;
  while (true) {
    int hol = -1; MenetFej f, h;                           // a legregebbi belso szektor
    for (int s = 0; s < MENET_SZEKT; s++) if (esp_partition_read(p, MENET_OFF + s * 4096UL, &h, sizeof h) == ESP_OK && menetFejJo(h) && (hol < 0 || h.sorsz < f.sorsz)) { hol = s; f = h; }
    if (hol < 0) break;
    NANO.println("L 0 0");
    if (esp_partition_read(p, MENET_OFF + hol * 4096UL, b, 4096) != ESP_OK) return false;
    bool megvan = false;
    if (menetAkt >= 0 && f.naplo == menetNaplo && f.sorsz <= menetSorsz) {                      // mar atkerult, csak a belso torlese maradt el?
      int k = tarKeres(f.sorsz);
      if (k < tarSzDb()) { megvan = true; for (int o = 0; o < 4096 && megvan; o += 256) { tarOlv(tarSz(k), o, c, 256); for (int i = 0; i < 256; i++) if (b[o + i] != 0xFF && b[o + i] != c[i]) megvan = false; } }
    }
    if (!megvan) {
      if (menetAkt < 0) menetNaplo = f.naplo;
      uint32_t uj = f.naplo == menetNaplo && f.sorsz > menetSorsz ? f.sorsz : menetSorsz + 1;
      MenetFej g = { MENET_MAGIC, uj, ~uj, menetNaplo }; int s = menetSzabad(); bool elso = menetAkt < 0;
      if (!tarTorol(s) || !tarIr(s, 16, b + 16, 4080) || !tarIr(s, 0, &g, sizeof g)) return false;    // a fejlec utoljara
      menetAkt = s; menetSorsz = uj; menetAlapJo = false;
      if (elso) { menetElso = s; menetElsoSo = uj; menetSzDb = 1; } else menetElsoKeresGyors();
      int i = MENET_HELY; while (i > 0 && menetUres(b + 16 + (i - 1) * 8, 8)) i--;
      menetHely = i; menetKulJegyez(); db++;
    }
    if (esp_partition_erase_range(p, MENET_OFF + hol * 4096UL, 4096) != ESP_OK) return false;
  }
  if (db) Serial.printf("Menet: %d darab (4 KB) atkerult a belso memoriabol a chipre.\n", db);
  return true;
}
void menetIndul() {                                        // a kmIndul() es a menetNvsBe() utan
  MenetZaro zar; menetKulso = false; menetKulHiba = 0;
  if (kmMeret >= 1048576UL) {
    menetKulso = true; menetBetolt();
    if (menetAkt < 0 && menetKulSo) {                      // volt mar chipunk, de ezen nincs ut: uj (ures) chip, vagy olvasasi hiba?
      bool ures = true; uint8_t t[16]; for (int s = 0, db = tarDb(); s < db && ures; s += 7) { kmOlvas(s * 4096UL, t, 16); ures = menetUres(t, 16); }
      if (!ures) { menetKulso = false; menetKulHiba = 2; }
    }
    if (menetKulso && !menetAtvesz()) menetKulsoKi("az atvetel nem sikerult");
  } else if (menetKulSo) menetKulHiba = 1;
  if (!menetKulso) menetBetolt();
  else if (menetAkt >= 0) menetKulJegyez();
  jegyBetolt(); jegyKell = true; menetUtoljara = 0;
  if (menetKulso) Serial.printf("Menet: az utak a kulso memoriaban, %d / %d szektor, jegyzek: %s\n", tarSzDb(), tarDb(), jegyVSo ? "van" : "meg nincs");
  else if (menetKulHiba) Serial.println(menetKulHiba == 2 ? "Menet: a chipen idegen vagy olvashatatlan adat van -> belso memoria." : "Menet: a kulso memoria nem erheto el -> belso memoria.");
}
void menetChipFigyel() {                                   // a loop()-bol: menet kozben is eszreveszi, ha a chip kiesett
  static unsigned long t = 0; if (!menetKulso || millis() - t < 10000) return; t = millis();
  if (!kmEl()) { MenetZaro zar; if (!kmEl()) menetKulsoKi("nem valaszol"); }
}

// ---------------- 29: tovabbi cimzettek ----------------
// A cimek CSAK az NVS-ben ("cimek") vannak; a programba, a naplokba es a nyilvanos taroloba nem kerulhetnek.
// jelzo: 1 sebesseg, 2 pontok idopontja, 4 menetido, 8 ut vegenek kihagyasa, 16 ut elejenek kihagyasa; meter 50-5000.
struct MenetCim { String cim; bool be; uint8_t jelzo; int meter; };
MenetCim menetCimek[3] = { { "", false, 24, 500 }, { "", false, 24, 500 }, { "", false, 24, 500 } };
bool menetCimJo(const String& s) {                          // legfeljebb 64 karakter, csak A-Za-z0-9._%+-@, egy @, mogotte pontos domain
  int n = s.length(); if (n < 6 || n > 64) return false;
  int at = -1;
  for (int i = 0; i < n; i++) {
    char c = s[i];
    if (c == '@') { if (at >= 0) return false; at = i; }
    else if (!(isalnum((unsigned char)c) && c < 127) && !strchr(at < 0 ? "._%+-" : ".-", c)) return false;
  }
  if (at < 1 || at > n - 4) return false;
  // 30: ugyanaz a minta, mint az oldalon es a Google-programban: ures domain-resz nincs, a vege legalabb 2 betu
  int pont = s.lastIndexOf('.'); if (pont <= at + 1 || n - pont - 1 < 2) return false;
  for (int i = at + 1; i <= pont; i++) if (s[i] == '.' && (i == at + 1 || s[i - 1] == '.')) return false;
  for (int i = pont + 1; i < n; i++) if (!isalpha((unsigned char)s[i])) return false;
  return true;
}
void menetCimBe() {
  pref.begin("cimek", true);
  for (int i = 0; i < 3; i++) {
    char k[4]; snprintf(k, sizeof k, "c%d", i); String c = pref.getString(k, "");
    snprintf(k, sizeof k, "b%d", i); bool be = pref.getBool(k, false);
    snprintf(k, sizeof k, "j%d", i); int j = pref.getUChar(k, 24);
    snprintf(k, sizeof k, "m%d", i); int m = pref.getInt(k, 500);
    menetCimek[i] = { menetCimJo(c) ? c : String(""), be, (uint8_t)(j & 31), m < 50 ? 50 : m > 5000 ? 5000 : m };
  }
  pref.end();
}
void menetCimMent() {
  pref.begin("cimek", false);
  for (int i = 0; i < 3; i++) {
    char k[4]; snprintf(k, sizeof k, "c%d", i); pref.putString(k, menetCimek[i].cim);
    snprintf(k, sizeof k, "b%d", i); pref.putBool(k, menetCimek[i].be);
    snprintf(k, sizeof k, "j%d", i); pref.putUChar(k, menetCimek[i].jelzo);
    snprintf(k, sizeof k, "m%d", i); pref.putInt(k, menetCimek[i].meter);
  }
  pref.end();
}
// a fejlec 9. mezoje: "cim,jelzo,meter|cim,jelzo,meter" (csak a bekapcsolt, ervenyes cimek)
static int menetCimFej(char* ki, size_t n) {
  int h = 0; ki[0] = 0;
  for (int i = 0; i < 3; i++) {
    const MenetCim& c = menetCimek[i]; if (!c.be || !menetCimJo(c.cim)) continue;
    int k = snprintf(ki + h, n - h, "%s%s,%u,%d", h ? "|" : "", c.cim.c_str(), (unsigned)c.jelzo, c.meter);
    if (k < 0 || h + k >= (int)n) { ki[h] = 0; break; } h += k;
  }
  return h;
}

// ---------------- kuldes ----------------
bool menetSajatLevel = true;                                       // 38.1: a sajat cimre jojjon-e level (NVS "tel" / "smail"); a Drive-ba KI allasban is felkerul az ut
int  menetGsVer = 0;                                               // 38.1: a Google-program valtozata (0 = meg nem tudjuk; a 4. elotti nem mondja meg: 3)
String menetGsId = "", menetGsKulcs = "";                          // NVS "menet"
uint32_t menetKSorsz = 0, menetKNaplo = 0; int menetKHely = 0;     // eddig van elkuldve
static bool menetUj(uint32_t so, int ve) { return menetKNaplo != menetNaplo || so > menetKSorsz || (so == menetKSorsz && ve > menetKHely); }
void menetNvsBe() {
  pref.begin("menet", true);
  menetGsId = pref.getString("id", ""); menetGsKulcs = pref.getString("k", "");
  menetGsVer = pref.getInt("gv", 0);
  menetKulSo = pref.getUInt("cs", 0); menetKulNaplo = pref.getUInt("cn", 0);   // 38
  menetKSorsz = pref.getUInt("ks", 0); menetKHely = pref.getInt("kh", 0); menetKNaplo = pref.getUInt("kn", 0);
  pref.end();
  menetCimBe();                                                    // 29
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
const int MENET_KULD_MAX = 15000; static bool menetTobb = false;   // 38: egy keresben legfeljebb ennyi pont (kb. 700 KB)
static int menetKuldEgyszer() {
  uint32_t igS = 0; int igH = 0, db = 0; size_t hossz = 0; char s[80]; menetTobb = false;
  auto sorIr = [&](const MenetPont& r) { return snprintf(s, sizeof s, "%lu,%ld,%ld,%d,%u\n", (unsigned long)r.ido, (long)r.la, (long)r.lo, (int)r.mag, (unsigned)r.seb); };
  struct Ut { uint32_t e, u; }; std::vector<Ut> jok; uint32_t kSo = 0; int kHe = 0;           // 38: csak a hatarnal hosszabb, meg nem (egeszben) elkuldott utak
  if (!menetUtak([&](const MenetUt& x, bool lezart) {
        if (!menetUj(x.vSo, x.vHe) || !menetUtJo(x)) return true;
        if (jok.empty()) { kSo = x.kSo; kHe = x.kHe - 1; }
        jok.push_back({ x.e, lezart ? x.u : 0xFFFFFFFFUL }); return true;
      })) return 0;
  auto benne = [&](uint32_t t) { for (auto& x : jok) if (t >= x.e && t <= x.u) return true; return false; };
  float ujKm = 0; uint32_t eI = 0; int32_t eA = 0, eO = 0;
  if (!jok.empty() && menetBejar([&](const MenetPont& r, uint32_t so, int ve) {
        if (!menetUj(so, ve) || !benne(r.ido)) return true;
        if (db >= MENET_KULD_MAX) { menetTobb = true; return false; }                            // 38: a tobbi a kovetkezo keresben
        if (eI && r.ido >= eI && r.ido - eI <= MENET_SZUNET_S) ujKm += tavolsag(eA / 1e6, eO / 1e6, r.la / 1e6, r.lo / 1e6) / 1000;
        eI = r.ido; eA = r.la; eO = r.lo; hossz += sorIr(r); db++; igS = so; igH = ve; return true;
      }, kSo, kHe) < 0) return 0;
  if (!db || ujKm < MENET_UJ_KM) { menetTobb = false; Serial.printf("Menet: nincs uj, legalabb %d km-es ut, nincs mit kuldeni.\n", menetMinKm); return 1; }
  bool ismert = menetKNaplo == menetNaplo; char fej[520], cf[300]; menetCimFej(cf, sizeof cf);      // 29: 9. mezo = tovabbi cimzettek
  int fn = snprintf(fej, sizeof fej, "%s;%08lX;%lu;%d;%lu;%d;%d;%d;%s;%d\n", menetGsKulcs.c_str(), (unsigned long)menetNaplo,
                    (unsigned long)(ismert ? menetKSorsz : 0), ismert ? menetKHely : 0, (unsigned long)igS, igH, db, FW_VERZIO, cf, menetSajatLevel ? 1 : 0);               // 38.1: 10. mezo = sajat level
  if (fn >= (int)sizeof fej) { Serial.println("Menet: tul hosszu kulcs."); return 0; }
  Serial.printf("Menet: %d pont kuldese a Google-nak (%u bajt)...\n", db, (unsigned)(hossz + fn));

  WiFiClientSecure kl; kl.setCACert(GOOGLE_CA); kl.setTimeout(GH_TIMEOUT); kl.setHandshakeTimeout(20);   // 25: 120 helyett 20 mp
  NANO.println("L 0 0");
  if (!kl.connect("script.google.com", 443)) { Serial.println("Menet: nem sikerult csatlakozni (vagy hibas tanusitvany)."); return 0; }
  kl.print(String("POST /macros/s/") + menetGsId + "/exec HTTP/1.1\r\nHost: script.google.com\r\nContent-Type: text/plain\r\nConnection: close\r\nContent-Length: " + String((unsigned)(hossz + fn)) + "\r\n\r\n");
  static uint8_t b[1024]; int n = 0; bool jo = true;
  auto kuld = [&](const char* c, int h) {
    for (int i = 0; i < h && jo; i++) { b[n++] = c[i]; if (n == (int)sizeof b) { jo = kl.write(b, n) == (size_t)n; n = 0; } }
  };
  kuld(fej, fn);
  menetBejar([&](const MenetPont& r, uint32_t so, int ve) { if (menetUj(so, ve) && benne(r.ido)) { int h = sorIr(r); kuld(s, h); } return jo && !(so == igS && ve == igH); }, kSo, kHe);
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
  WiFiClientSecure kl2; kl2.setCACert(GOOGLE_CA); kl2.setHandshakeTimeout(20); HTTPClient h; h.setTimeout(GH_TIMEOUT); String v;
  if (h.begin(kl2, hely)) { if (h.GET() == 200) v = h.getString(); h.end(); }
  v.trim();
  unsigned long vs = 0; int vh = 0, gv = 0;                        // 38.1: a 4. valtozattol az "OK" utan a Google-program szama is jon
  if (v.startsWith("OK ") && sscanf(v.c_str(), "OK %*u %*d %d", &gv) != 1) gv = 3;
  if (gv && gv != menetGsVer) { menetGsVer = gv; pref.begin("menet", false); pref.putInt("gv", gv); pref.end(); }
  if (sscanf(v.c_str(), "OK %lu %d", &vs, &vh) == 2 && vs == igS && vh == igH) { menetKuldve(igS, igH); Serial.println("Menet: ELKULDVE, a Google visszaigazolta."); return 1; }
  if (sscanf(v.c_str(), "VAN %lu %d", &vs, &vh) == 2 && menetUj(vs, vh) && (vs < igS || (vs == igS && vh <= igH))) { menetKuldve(vs, vh); return 2; }
  Serial.printf("Menet: nincs visszaigazolas (%s) -> kesobb ujra.\n", v.length() ? v.substring(0, 60).c_str() : "ures valasz");
  return 0;
}
bool menetKuld(bool kezi) {
  if (!menetGsId.length()) { if (kezi) Serial.println("Menet: nincs megadva a Google-cim (gs parancs)."); return true; }
  if (WiFi.status() != WL_CONNECTED) { if (kezi) Serial.println("Menet: nincs WiFi ('wifi' parancs)."); return false; }
  if (veszMod) { if (kezi) Serial.println("Menet: a Nano visszaallitasa folyik, most nem kuld."); return false; }   // 25
  if (menetKulHiba == 1) { if (kezi) Serial.println("Menet: a kulso memoria nem erheto el; a kuldes megvarja, hogy a rajta levo utak ne maradjanak ki."); return false; }   // 38
  menetMent("kuldes elott");
  int e = 0;
  for (int k = 0; k < 40; k++) {                                   // 38: sok ut tobb reszletben
    e = menetKuldEgyszer();
    if (e != 1) e = menetKuldEgyszer();                            // egy ujraproba; ha ez sem megy, a kovetkezo WiFi-nel
    if (e != 1 || !menetTobb) break;
  }
  return e == 1;
}

// ---------------- kiiras ----------------
void menetAllapot() {
  float km = 0; uint32_t e = 0, u = 0; int utak = 0, uj = 0;
  if (!menetVanHely()) { Serial.println("Menet: a terulet nem hasznalhato (nincs meg, vagy a Nano visszaallasi csomagja 96 KB-nal nagyobb)."); return; }
  if (!menetUtak([&](const MenetUt& x, bool) { utak++; km += x.km; if (!e) e = x.e; u = x.u; if (menetUj(x.vSo, x.vHe)) uj++; return true; })) { Serial.println("Menet: az utak jegyzeke epp epul."); return; }
  if (!menetRamDb && u) menetUtoljara = u;                         // 30
  char a[24] = "-", b[24] = "-"; if (utak) { menetIdoSzoveg(e, a, sizeof a); menetIdoSzoveg(u, b, sizeof b); }
  Serial.printf("Menet: %s, %d%% betelt, %d ut, %.1f km, %s ... %s | elkuldetlen ut: %d | RAM-ban: %d | elveszett: %lu, irasi hiba: %lu, utolso iras %lu ms | hatar: %d km | pontkoz: %d m | Google: %s | szabad RAM: %lu\n",
                menetKulso ? "KULSO memoria" : "belso memoria", menetTele(), utak, km, a, b, uj, menetRamDb, (unsigned long)menetElveszett, (unsigned long)menetIrasHiba,
                (unsigned long)menetIrasMs, menetMinKm, menetTavM, menetGsId.length() ? "beallitva" : "NINCS beallitva", (unsigned long)ESP.getFreeHeap());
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
    u = r.ido; return true;
  });
  if (nyitva) Serial.println("</trkseg></trk>");
  Serial.println("</gpx>");
}
