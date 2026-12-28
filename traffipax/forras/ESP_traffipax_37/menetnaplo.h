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
// HOL: a 128 KB-os SPIFFS-terulet VEGEN 32 KB (37-ig 48 KB). Az elejen a Nano visszaallasi csomagja van (nyersen irva!),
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

// 37: a tarolt szektorok sorszam szerint (azonos sorszambol csak egy szamit)
static void menetRendez(const esp_partition_t* p) {
  uint32_t so[MENET_SZEKT]; MenetFej f; menetSorDb = 0;
  for (int s = 0; s < MENET_SZEKT; s++) {
    if (!menetFej(p, s, f)) continue;
    int i = menetSorDb; while (i > 0 && so[i - 1] > f.sorsz) i--;
    if (i > 0 && so[i - 1] == f.sorsz) continue;
    for (int j = menetSorDb; j > i; j--) { so[j] = so[j - 1]; menetSor[j] = menetSor[j - 1]; }
    so[i] = f.sorsz; menetSor[i] = s; menetSorDb++;
  }
  menetElsoSo = menetSorDb ? so[0] : 0;
}
static int menetSzabad() {                                 // hova irhatunk uj szektort: ures hely, vagy ha nincs, a legregebbi
  for (int s = 0; s < MENET_SZEKT; s++) { bool van = false; for (int i = 0; i < menetSorDb; i++) if (menetSor[i] == s) van = true; if (!van) return s; }
  return menetSor[0];
}
// 37: a regi (80 KB-tol kezdodo) terulet elso 16 KB-jabol az uj teruletre menti, amit a Nano-csomag nem irt felul.
// Tapkieses kozben is biztonsagos: a masolat fejlece (sorszama) kerul be utoljara, a regi peldany csak utana torlodik.
static void menetAtment(const esp_partition_t* p) {
  uint32_t r = MENET_REGI_OFF; if (elozoVer && elozoCim == p->address && elozoOff + elozoMeret > r) r = (elozoOff + elozoMeret + 4095) & ~4095UL;
  static uint8_t b[256], e[256]; int at = 0, el = 0;
  while (true) {
    uint32_t hol = 0; MenetFej f, g;                       // a legujabb meg at nem mentett regi szektor
    for (uint32_t c = r; c < MENET_OFF; c += 4096)
      if (esp_partition_read(p, c, &f, sizeof f) == ESP_OK && f.magic == MENET_MAGIC && f.fordSorsz == ~f.sorsz && (!hol || f.sorsz > g.sorsz)) { hol = c; g = f; }
    if (!hol) break;
    menetRendez(p); bool megvan = false; MenetFej h;
    for (int i = 0; i < menetSorDb; i++) if (menetFej(p, menetSor[i], h) && h.sorsz == g.sorsz) megvan = true;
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
static void menetBetolt(const esp_partition_t* p) {      // hol tartunk? (legnagyobb sorszamu szektor, utolso foglalt hely)
  menetAtment(p); menetRendez(p);                         // 37
  menetAkt = -1; menetSorsz = 0; menetHely = MENET_HELY; menetAlapJo = false; MenetFej f; uint8_t r[8];
  if (menetSorDb && menetFej(p, menetSor[menetSorDb - 1], f)) { menetSorsz = f.sorsz; menetNaplo = f.naplo; menetAkt = menetSor[menetSorDb - 1]; }
  if (menetAkt >= 0) {
    int i = MENET_HELY;
    while (i > 0 && esp_partition_read(p, menetCim(menetAkt, i - 1), r, 8) == ESP_OK && menetUres(r, 8)) i--;
    menetHely = i;
  } else menetNaplo = esp_random();                       // uj naplo
  menetKesz = true;
}
static bool menetUjSzektor(const esp_partition_t* p) {    // a kovetkezo (legregebbi) szektor torlese
  int s = menetSzabad(); uint32_t cim = MENET_OFF + s * 4096UL, uj = menetSorsz + 1;
  if (menetKNaplo == menetNaplo && menetKSorsz >= uj) uj = menetKSorsz + 1;   // 37: ha a legujabb szektor elveszett, az uj pontok ne szamitsanak mar elkuldottnek
  MenetFej f = { MENET_MAGIC, uj, ~uj, menetNaplo };
  if (esp_partition_erase_range(p, cim, 4096) != ESP_OK || esp_partition_write(p, cim, &f, sizeof f) != ESP_OK) return false;
  menetRendez(p); menetAkt = s; menetSorsz = uj; menetHely = 0; menetAlapJo = false; return true;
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
    menetHely += n / 8; i += k; menetUtoljara = menetAlap.ido;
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

// 25: egy szektor (fejlec utani) tartalma -> pontok; f(pont) false = eleg
template <class F> bool menetSzektor(const uint8_t* b, int vege, F f) {
  MenetPont r = {}; bool jo = false; int i = 0;
  while (i < vege) {
    MenetKul d; memcpy(&d, b + i * 8, 8);
    if (d.dla == MENET_TELJES && i + 3 <= vege) {
      MenetTel t; memcpy(&t, b + i * 8, 24);
      if (menetEll(&t, 23) == t.ell) { r = { t.ido, t.la, t.lo, t.mag, t.seb }; jo = true; i += 3; if (r.ido >= MENET_MIN_IDO && !f(r)) return false; continue; }
    } else if (jo && !menetUres(&d, 8) && menetEll(&d, 7) == d.ell) {
      r.la += d.dla; r.lo += d.dlo; r.ido += d.dt; r.mag += d.dmag; r.seb = d.seb; i++; if (r.ido >= MENET_MIN_IDO && !f(r)) return false; continue;
    }
    jo = false; i++;
  }
  return true;
}

// vegigmegy a tarolt pontokon idorendben: f(pont, szektor-sorszam, a pont VEGE a szektorban)
template <class F> int menetBejar(F f) {
  const esp_partition_t* p = menetHol(); if (!p) return -1;
  if (!menetKesz) menetBetolt(p);
  if (menetAkt < 0) return 0;
  int db = 0; MenetFej h; uint8_t b[24]; unsigned long tL = millis();
  for (int k = 0; k < menetSorDb; k++) {
    int s = menetSor[k]; if (!menetFej(p, s, h)) continue;
    MenetPont r = {}; bool jo = false; int i = 0, vege = s == menetAkt ? menetHely : MENET_HELY;
    while (i < vege) {
      if (millis() - tL >= 200) { tL = millis(); NANO.println("L 0 0"); }   // a Nano kozben is kapjon uzenetet
      if (esp_partition_read(p, menetCim(s, i), b, 8) != ESP_OK) break;
      MenetKul d; memcpy(&d, b, 8);
      if (d.dla == MENET_TELJES && i + 3 <= vege && esp_partition_read(p, menetCim(s, i), b, 24) == ESP_OK) {
        MenetTel t; memcpy(&t, b, 24);
        if (menetEll(&t, 23) == t.ell) { r = { t.ido, t.la, t.lo, t.mag, t.seb }; jo = true; i += 3; if (r.ido >= MENET_MIN_IDO) { f(r, h.sorsz, i); db++; } continue; }
      } else if (jo && !menetUres(b, 8) && menetEll(&d, 7) == d.ell) {
        r.la += d.dla; r.lo += d.dlo; r.ido += d.dt; r.mag += d.dmag; r.seb = d.seb; i++; if (r.ido >= MENET_MIN_IDO) { f(r, h.sorsz, i); db++; } continue;
      }
      jo = false; i++;                                             // serult / ures hely: a kovetkezo teljes pontig kihagyjuk
    }
  }
  return db;
}

// 25: a telefonos oldal (masik szal) olvasasa: vegig a tarolt + a meg RAM-ban levo pontokon; f(pont) false = eleg.
// Szektoronkent masol, a zar csak addig all. false = a naplo most nem elerheto.
template <class F> bool menetOlvas(F f) {
  uint8_t* b = (uint8_t*)malloc(4096); if (!b) return false;
  MenetPont* ram = nullptr; int ramDb = 0, akt, hely, sorDb; uint8_t sr[MENET_SZEKT]; uint32_t sorsz = 0; const esp_partition_t* p; bool jo = true;
  { MenetZaro zar;
    p = menetKesz ? menetHol() : nullptr; akt = menetAkt; hely = menetHely; ramDb = menetRamDb; sorsz = menetSorsz; sorDb = menetSorDb; memcpy(sr, menetSor, sizeof sr);
    if (p && ramDb) { ram = (MenetPont*)malloc(ramDb * sizeof(MenetPont)); if (ram) memcpy(ram, menetRam, ramDb * sizeof(MenetPont)); else jo = false; }
  }
  if (!p || !jo) { free(b); return false; }
  uint32_t ig = ramDb ? ram[0].ido : 0xFFFFFFFFUL, elozoSor = 0; bool megy = true;   // ha kozben kiirta a RAM-ot, ne jojjon ketszer
  for (int k = 0; akt >= 0 && k < sorDb && megy; k++) {
    int s = sr[k]; MenetFej h; esp_err_t e;
    { MenetZaro zar; e = esp_partition_read(p, MENET_OFF + s * 4096UL, b, 4096); }
    memcpy(&h, b, sizeof h);
    if (e != ESP_OK || h.magic != MENET_MAGIC || h.fordSorsz != ~h.sorsz || h.sorsz <= elozoSor || h.sorsz > sorsz) continue;   // 26: a pillanatkep utan nyitott szektor kimarad
    elozoSor = h.sorsz; megy = menetSzektor(b + 16, s == akt ? hely : MENET_HELY, [&](const MenetPont& r) { return r.ido >= ig ? true : f(r); });
  }
  for (int i = 0; i < ramDb && megy; i++) megy = ram[i].ido < MENET_MIN_IDO ? true : f(ram[i]);
  free(ram); free(b); return true;
}
// ---------------- 27: legrovidebb ut ----------------
// A csuszkanal (1-400 km) rovidebb ut nem szamit utnak: nem kuldi el, a telefonos oldal sem mutatja / tolti le.
// A pontjai ettol meg a flashbe kerulnek (elore nem tudhato, milyen hosszu lesz), de "elkuldetlenek" maradnak.
// Egy utnak szamit, ami kozben nincs 3 oranal hosszabb szunet (tankolas, ebed nem vagja ketté).
int menetMinKm = 1;                                         // km; NVS "tel" / "mkm"
const uint32_t MENET_EGYBEN_S = 3UL * 3600;
const float    MENET_UJ_KM = 1.0f;                          // az elkuldetlen resz is legalabb ennyi (hazaeres utani arrebballas ne menjen kulon)
struct MenetSzuro {
  struct Ut { uint32_t e, u; };
  std::vector<Ut> jo; uint32_t e = 0, u = 0, veg = 0; int32_t la = 0, lo = 0; float km = 0; bool van = false, elso = true, utolsoJo = false;
  void pont(const MenetPont& r) {
    if (van && (r.ido < u || r.ido - u > MENET_EGYBEN_S)) zar();
    if (!van) { van = true; e = r.ido; km = 0; }
    else if (r.ido - u <= MENET_SZUNET_S) km += tavolsag(la / 1e6, lo / 1e6, r.la / 1e6, r.lo / 1e6) / 1000;
    u = r.ido; la = r.la; lo = r.lo;
  }
  void zar() {                                              // egy ut vege: eleg hosszu-e
    if (!van) return;
    float h = menetMinKm;
    if (elso && menetElsoSo > 1 && h > 100) h = 100;    // az elejet mar felulirta a naplo: a maradek 100 km eleg
    utolsoJo = km >= h; if (utolsoJo) { jo.push_back({ e, u }); veg = u; }
    van = false; elso = false;
  }
  void vege() { zar(); if (utolsoJo) jo.back().u = 0xFFFFFFFFUL; }          // a kozben erkezo pontok is ehhez az uthoz tartoznak
  bool benne(uint32_t t) const { for (auto& x : jo) if (t >= x.e && t <= x.u) return true; return false; }
};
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
struct MenetUtAdat { uint32_t e, u, mt; float km, fel, le, mn, mx; uint8_t max; bool resz; };
struct MenetUtak {
  std::vector<MenetUtAdat> ut; bool van = false, elso = true; uint32_t u = 0; int32_t la = 0, lo = 0; uint8_t sebE = 0; MenetUtAdat a; MenetMagas m;
  void pont(const MenetPont& r) {
    if (van && (r.ido < u || r.ido - u > MENET_EGYBEN_S)) zar();
    if (!van) { van = true; a = MenetUtAdat(); a.e = r.ido; m = MenetMagas(); a.resz = elso && menetElsoSo > 1; }
    else { uint32_t d = r.ido - u; if (d <= MENET_SZUNET_S) { a.km += tavolsag(la / 1e6, lo / 1e6, r.la / 1e6, r.lo / 1e6) / 1000; if (r.seb > 0 || sebE > 0) a.mt += d; } }
    if (r.seb > a.max) a.max = r.seb;
    m.be(r.mag); u = r.ido; la = r.la; lo = r.lo; sebE = r.seb;
  }
  void zar() {
    if (!van) return;
    m.vege(); a.u = u; a.fel = m.fel; a.le = m.le; a.mn = m.mn; a.mx = m.mx;
    float h = menetMinKm; if (elso && menetElsoSo > 1 && h > 100) h = 100;
    if (a.km >= h) ut.push_back(a);
    van = false; elso = false;
  }
  void vege() { zar(); }
};
int menetTele() {                                          // a naplo telitettsege (%)
  if (menetAkt < 0) return 0;
  return ((menetSorDb - 1) * MENET_HELY + menetHely) * 100 / (MENET_SZEKT * MENET_HELY);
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
String menetGsId = "", menetGsKulcs = "";                          // NVS "menet"
uint32_t menetKSorsz = 0, menetKNaplo = 0; int menetKHely = 0;     // eddig van elkuldve
static bool menetUj(uint32_t so, int ve) { return menetKNaplo != menetNaplo || so > menetKSorsz || (so == menetKSorsz && ve > menetKHely); }
void menetNvsBe() {
  pref.begin("menet", true);
  menetGsId = pref.getString("id", ""); menetGsKulcs = pref.getString("k", "");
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
static int menetKuldEgyszer() {
  uint32_t igS = 0; int igH = 0, db = 0; size_t hossz = 0; char s[80];
  auto sorIr = [&](const MenetPont& r) { return snprintf(s, sizeof s, "%lu,%ld,%ld,%d,%u\n", (unsigned long)r.ido, (long)r.la, (long)r.lo, (int)r.mag, (unsigned)r.seb); };
  MenetSzuro z;                                                    // 27: csak a hatarnal hosszabb utak
  if (menetBejar([&](const MenetPont& r, uint32_t, int) { z.pont(r); }) < 0) return 0;
  z.vege();
  float ujKm = 0; uint32_t eI = 0; int32_t eA = 0, eO = 0;
  if (menetBejar([&](const MenetPont& r, uint32_t so, int ve) {
        if (!menetUj(so, ve) || !z.benne(r.ido)) return;
        if (eI && r.ido >= eI && r.ido - eI <= MENET_SZUNET_S) ujKm += tavolsag(eA / 1e6, eO / 1e6, r.la / 1e6, r.lo / 1e6) / 1000;
        eI = r.ido; eA = r.la; eO = r.lo; hossz += sorIr(r); db++; igS = so; igH = ve;
      }) < 0) return 0;
  if (!db || ujKm < MENET_UJ_KM) { Serial.printf("Menet: nincs uj, legalabb %d km-es ut, nincs mit kuldeni.\n", menetMinKm); return 1; }
  bool ismert = menetKNaplo == menetNaplo; char fej[520], cf[300]; menetCimFej(cf, sizeof cf);      // 29: 9. mezo = tovabbi cimzettek
  int fn = snprintf(fej, sizeof fej, "%s;%08lX;%lu;%d;%lu;%d;%d;%d;%s\n", menetGsKulcs.c_str(), (unsigned long)menetNaplo,
                    (unsigned long)(ismert ? menetKSorsz : 0), ismert ? menetKHely : 0, (unsigned long)igS, igH, db, FW_VERZIO, cf);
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
  menetBejar([&](const MenetPont& r, uint32_t so, int ve) { if (jo && menetUj(so, ve) && z.benne(r.ido)) { int h = sorIr(r); kuld(s, h); } });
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
  unsigned long vs = 0; int vh = 0;
  if (sscanf(v.c_str(), "OK %lu %d", &vs, &vh) == 2 && vs == igS && vh == igH) { menetKuldve(igS, igH); Serial.println("Menet: ELKULDVE, a Google visszaigazolta."); return 1; }
  if (sscanf(v.c_str(), "VAN %lu %d", &vs, &vh) == 2 && menetUj(vs, vh) && (vs < igS || (vs == igS && vh <= igH))) { menetKuldve(vs, vh); return 2; }
  Serial.printf("Menet: nincs visszaigazolas (%s) -> kesobb ujra.\n", v.length() ? v.substring(0, 60).c_str() : "ures valasz");
  return 0;
}
bool menetKuld(bool kezi) {
  if (!menetGsId.length()) { if (kezi) Serial.println("Menet: nincs megadva a Google-cim (gs parancs)."); return true; }
  if (WiFi.status() != WL_CONNECTED) { if (kezi) Serial.println("Menet: nincs WiFi ('wifi' parancs)."); return false; }
  if (veszMod) { if (kezi) Serial.println("Menet: a Nano visszaallitasa folyik, most nem kuld."); return false; }   // 25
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
  if (db > 0) menetUtoljara = u;                                   // 30
  if (db < 0) { Serial.println("Menet: a terulet nem hasznalhato (nincs meg, vagy a Nano visszaallasi csomagja 96 KB-nal nagyobb)."); return; }
  char a[24] = "-", b[24] = "-"; if (db) { menetIdoSzoveg(e, a, sizeof a); menetIdoSzoveg(u, b, sizeof b); }
  Serial.printf("Menet: %d pont a flashben, %d ut, %.1f km, %s ... %s | elkuldetlen: %d | RAM-ban: %d | elveszett: %lu, irasi hiba: %lu, utolso iras %lu ms | hatar: %d km | pontkoz: %d m | Google: %s | szabad RAM: %lu\n",
                db, utak, km, a, b, uj, menetRamDb, (unsigned long)menetElveszett, (unsigned long)menetIrasHiba,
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
    u = r.ido;
  });
  if (nyitva) Serial.println("</trkseg></trk>");
  Serial.println("</gpx>");
}
