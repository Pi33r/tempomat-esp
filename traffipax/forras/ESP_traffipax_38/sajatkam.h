// sajatkam.h - 36: A TELEFONROL FELVETT TRAFFIPAXOK (Bence kerese, 2026-12-27)
//   Dupla koppintas az oldalon -> "kf": az aktualis GPS-hely, irany es sebesseg. Rogton jelez is (mindket iranybol), a traffipaxlista
//   mellett. Megallva az oldalon beallithato a pontos hely (terkep), a kor sugara, a hatar es a meresi irany ("ks"), torolheto ("kt").
//   Kikapcsolas: ha a koppintas (vagy a CRUISE hosszu nyomasa) egy jelzett vagy epp elhagyott traffipaxnal tortenik, akkor azt a helyet
//   kapcsolja ki ("rejt" lista): nem jelez, es a naploba sem kerul. A Felvett traffipaxok fulon visszakapcsolhato.
//   Tarolas: sajat NVS ("skam"), a frissites es a gyari visszaallitas nem torli. A GitHubra NEM megy fel.
//   Sorszamozas: 0..KAMERA_DB-1 a lista, KAMERA_DB.. a felvettek -> mindenhol kam(i) es kamDb().
#pragma once
#include <Preferences.h>
#include <math.h>
const int SK_MAX = 40;
struct SajatKam {
  uint32_t id, ido;            // ido: GPS-ido (0 = nem volt)
  int32_t  lat, lon;           // a beallitott hely (millionyi fok)
  int32_t  lat0, lon0;         // ahol a koppintas tortent
  int16_t  ir;                 // haladasi irany a koppintaskor (-1 = nem volt)
  uint8_t  seb, hatar, sugar;  // GPS-sebesseg, sebesseghatar, bizonytalansag (m)
  uint8_t  mod;                // 0 = mindket irany, 1 = amerre mentem, 2 = szembol
  uint8_t  kesz, ki;           // kesz: az oldalon mar beallitva; ki: kikapcsolva
};
static_assert(sizeof(SajatKam) == 32, "SajatKam meret");
struct SkRejt { uint32_t id, ido; int32_t lat, lon; int16_t irany; uint8_t hatar, ures; };       // a traffipaxlista kikapcsolt helye
static_assert(sizeof(SkRejt) == 20, "SkRejt meret");
static SkRejt skR[SK_MAX]; static int skRDb = 0;
static SajatKam sk[SK_MAX]; static Kamera skK[SK_MAX]; static int skDb = 0; static uint32_t skVer = 1;
static SemaphoreHandle_t skZar = xSemaphoreCreateMutex();           // a webszerver masik szalon olvassa
struct SkZaro { SkZaro() { xSemaphoreTake(skZar, portMAX_DELAY); } ~SkZaro() { xSemaphoreGive(skZar); } };

inline int kamDb() { return KAMERA_DB + skDb; }
inline const Kamera& kam(int i) { return i < KAMERA_DB ? KAMERAK[i] : skK[i - KAMERA_DB]; }
inline int kamSugar(int i) { return i < KAMERA_DB ? 0 : sk[i - KAMERA_DB].sugar; }      // ennyivel korabban jelez

// ki van-e kapcsolva: a sajatnal a jelzoje, a lista helyenel a 40 m-en beluli, azonos iranyt mero kikapcsolt hely (a lista frissulhet,
// ezert nem sorszam, hanem hely szerint)
static bool skIllik(const SkRejt& q, const Kamera& k) {
  int32_t a = k.lat - q.lat, o = k.lon - q.lon;
  if (labs(a) > 400 || labs(o) > 700) return false;
  float dy = a * 0.1112f, dx = o * 0.1112f * cosf(q.lat / 1e6f * 0.0174533f);
  if (dy * dy + dx * dx > 1600) return false;
  if (k.irany < 0 || q.irany < 0) return true;
  int e = abs(k.irany - q.irany) % 360; return (e > 180 ? 360 - e : e) <= 60;
}
inline bool kamKi(int i) {
  if (i >= KAMERA_DB) return sk[i - KAMERA_DB].ki;
  for (int k = 0; k < skRDb; k++) if (skIllik(skR[k], KAMERAK[i])) return true;
  return false;
}

static void skEpit() {                                   // a jelzeshez hasznalt alak
  for (int i = 0; i < skDb; i++) {
    const SajatKam& s = sk[i]; Kamera k; memset(&k, 0, sizeof k);
    k.lat = s.lat; k.lon = s.lon; k.maxspeed = s.hatar;
    k.irany = s.mod == 0 || s.ir < 0 ? -1 : s.mod == 1 ? s.ir : (s.ir + 180) % 360;
    skK[i] = k;
  }
}
static bool skMent() {
  Preferences p; if (!p.begin("skam", false)) return false;
  bool jo = skDb ? p.putBytes("l", sk, skDb * sizeof(SajatKam)) == skDb * sizeof(SajatKam) : (!p.isKey("l") || p.remove("l"));
  if (jo) jo = skRDb ? p.putBytes("r", skR, skRDb * sizeof(SkRejt)) == skRDb * sizeof(SkRejt) : (!p.isKey("r") || p.remove("r"));
  p.end(); return jo;
}
void skBetolt() {
  Preferences p; if (!p.begin("skam", true)) return;
  size_t n = p.isKey("l") ? p.getBytesLength("l") : 0;
  if (n && n % sizeof(SajatKam) == 0 && n <= sizeof sk && p.getBytes("l", sk, n) == n) skDb = n / sizeof(SajatKam);
  n = p.isKey("r") ? p.getBytesLength("r") : 0;
  if (n && n % sizeof(SkRejt) == 0 && n <= sizeof skR && p.getBytes("r", skR, n) == n) skRDb = n / sizeof(SkRejt);
  p.end(); skEpit();
  Serial.printf("Felvett traffipaxok: %d, kikapcsolt helyek: %d\n", skDb, skRDb);
}
// a GPS-sebesseghez legkozelebbi szokasos hatar: csak kiindulas, az oldalon atallithato
static uint8_t skHatar(float v) {
  const uint8_t h[] = { 30, 50, 70, 90, 110, 130 }; uint8_t b = 50;
  if (v < 10) return 50;
  for (uint8_t x : h) if (fabsf(x - v) < fabsf(b - v)) b = x;
  return b;
}
static int skHol(uint32_t id) { for (int i = 0; i < skDb; i++) if (sk[i].id == id) return i; return -1; }
static uint32_t skUjId() {
  uint32_t id = 1; for (int i = 0; i < skDb; i++) if (sk[i].id >= id) id = sk[i].id + 1;
  for (int i = 0; i < skRDb; i++) if (skR[i].id >= id) id = skR[i].id + 1;
  return id;
}
// modositas: elotte masolat, sikertelen mentesnel minden visszaall
struct SkMod {
  SkZaro z; static SajatKam a[SK_MAX]; static SkRejt b[SK_MAX]; int adb, bdb;
  SkMod() : adb(skDb), bdb(skRDb) { memcpy(a, sk, sizeof sk); memcpy(b, skR, sizeof skR); }
  const char* vege() {
    if (!skMent()) { memcpy(sk, a, sizeof sk); memcpy(skR, b, sizeof skR); skDb = adb; skRDb = bdb; skMent(); skEpit(); return "Nem sikerült elmenteni."; }
    skEpit(); skVer++; return nullptr;
  }
};
SajatKam SkMod::a[SK_MAX]; SkRejt SkMod::b[SK_MAX];

static const char* skFelvesz(double la, double lo, float v, float ir, uint32_t ido) {
  if (skDb >= SK_MAX) return "Betelt: 40 felvett traffipax fér el. Törölj a régiekből.";
  SkMod m; SajatKam s; memset(&s, 0, sizeof s);
  s.id = skUjId(); s.ido = ido; s.lat = s.lat0 = (int32_t)lround(la * 1e6); s.lon = s.lon0 = (int32_t)lround(lo * 1e6);
  s.ir = v >= 10 ? (int16_t)((int)lroundf(ir) % 360) : -1; s.seb = v > 255 ? 255 : (uint8_t)lroundf(v); s.hatar = skHatar(v); s.sugar = 50;
  sk[skDb++] = s;
  return m.vege();
}
static const char* skTorol(uint32_t id) {
  int i = skHol(id); if (i < 0) return "Ez a traffipax már nincs meg.";
  SkMod m; memmove(sk + i, sk + i + 1, (skDb - i - 1) * sizeof(SajatKam)); skDb--;
  return m.vege();
}
static const char* skAllit(uint32_t id, long la, long lo, int su, int ha, int mo) {
  int i = skHol(id); if (i < 0) return "Ez a traffipax már nincs meg.";
  if (labs(la - sk[i].lat0) > 20000 || labs(lo - sk[i].lon0) > 30000) return "Túl messze van attól, ahol felvetted.";   // kb. 2 km
  if (su < 5 || su > 50 || ha < 10 || ha > 130 || mo < 0 || mo > 2 || (mo && sk[i].ir < 0)) return "Hibás beállítás.";
  SkMod m; SajatKam& s = sk[i]; s.lat = la; s.lon = lo; s.sugar = su; s.hatar = ha; s.mod = mo; s.kesz = 1;
  return m.vege();
}
// a kam(i) hely kikapcsolasa; id: a visszakapcsolashoz
static const char* skKikapcsol(int i, uint32_t ido, uint32_t& id) {
  if (i >= KAMERA_DB) { SkMod m; id = sk[i - KAMERA_DB].id; sk[i - KAMERA_DB].ki = 1; return m.vege(); }
  if (skRDb >= SK_MAX) return "Betelt: 40 kikapcsolt hely fér el. Kapcsolj vissza párat.";
  SkMod m; const Kamera k = KAMERAK[i]; id = skUjId();
  skR[skRDb++] = { id, ido, k.lat, k.lon, k.irany, k.maxspeed, 0 };
  return m.vege();
}
static const char* skVissza(uint32_t id) {               // visszakapcsolas
  int i = skHol(id);
  if (i >= 0) { SkMod m; sk[i].ki = 0; return m.vege(); }
  for (int k = 0; k < skRDb; k++) if (skR[k].id == id) {
    SkMod m; memmove(skR + k, skR + k + 1, (skRDb - k - 1) * sizeof(SkRejt)); skRDb--; return m.vege();
  }
  return "Ez a hely már nincs kikapcsolva.";
}
static const char* skRejtVissza(SkRejt q) {               // 36.1: egy visszakapcsolt listas hely ujra ki
  if (skRDb >= SK_MAX) return "Betelt: 40 kikapcsolt hely fér el. Kapcsolj vissza párat.";
  SkMod m; q.id = skUjId(); skR[skRDb++] = q; return m.vege();
}
// {"k":[[id, ido, lat, lon, lat0, lon0, irany, seb, hatar, sugar, mod, kesz, ki], ...], "r":[[id, ido, lat, lon, hatar], ...]}
String skJson() {
  SkZaro z; String j; j.reserve(skDb * 95 + skRDb * 50 + 32); j = "{\"k\":["; char b[140];
  for (int i = 0; i < skDb; i++) {
    const SajatKam& s = sk[i];
    snprintf(b, sizeof b, "%s[%lu,%lu,%ld,%ld,%ld,%ld,%d,%d,%d,%d,%d,%d,%d]", i ? "," : "", (unsigned long)s.id, (unsigned long)s.ido, (long)s.lat, (long)s.lon,
             (long)s.lat0, (long)s.lon0, s.ir, s.seb, s.hatar, s.sugar, s.mod, s.kesz, s.ki); j += b;
  }
  j += "],\"r\":[";
  for (int i = 0; i < skRDb; i++) { snprintf(b, sizeof b, "%s[%lu,%lu,%ld,%ld,%d]", i ? "," : "", (unsigned long)skR[i].id, (unsigned long)skR[i].ido, (long)skR[i].lat, (long)skR[i].lon, skR[i].hatar); j += b; }
  return j + "]}";
}
