// kameralista.h - 34: A TRAFFIPAXLISTA KULON FAJL A GITHUBON (Bence kerese, 2026-12-27)
//   GitHub: traffipax/kamerak.csv, soronkent egy kamera:  szelesseg, hosszusag, hatar, irany, megjegyzes
//     47.665254, 19.432993, 50, -1, Iklad - Szabadsag ut
//     hatar: km/h (0 = ismeretlen); irany: -1 = mindket iranybol jelez, 0-359 = csak ezt a haladasi iranyt meri (autopalya)
//     # megjegyzes; a "# datum: 2026-12-27 16:50" sor latszik az oldalon: minden modositaskor at kell irni.
//   Uj kamerahoz eleg a csv-be egy sor: nem kell forditas, sem uj ESP-program. Az ESP a WiFi-re csatlakozas utan az ETag
//   alapjan latja, hogy valtozott-e a fajl; ha nem, semmit nem tolt le.
// HOL VAN: a 64 KB-os "coredump" adatterulet VEGEN (a program nem hasznalta; a frissites nem irja felul). Osszeomlaskor
//   az ESP az elejere irhat: ha a listat is elerne, az ellenorzoosszeg nem egyezik -> a beepitett lista (kamerak.h) el,
//   es a kovetkezo WiFi-n ujra letolti. Iras kozbeni aramszunetnel ugyanigy.
#pragma once
#include <esp_partition.h>
#include <spi_flash_mmap.h>

const char* GH_KAMERAK = "https://raw.githubusercontent.com/Pi33r/tempomat-esp/main/traffipax/kamerak.csv";
const uint32_t KL_JEL = 0x31304C4B;                      // "KL01"
const int      KL_MAX = 4500, KL_MIN = KAMERA_BE_DB / 2; // ennyi fer el / ennel kevesebbet nem fogad el (csonka vagy elrontott fajl)
const int      KL_TOMB = 128;
struct KlFej { uint32_t jel, db, hely, crc, hibas; char etag[84]; char nev[32]; uint32_t fejCrc; };
static_assert(sizeof(Kamera) == 12, "kameralista: meret");

static const uint8_t* klMem = nullptr;                   // a terulet a memoriaba kepezve (nem foglal RAM-ot)
static KlFej klFej = {};                                 // jel == KL_JEL: a letoltott lista el
bool kamListaKesz = false; int kamGhProba = 0;           // ebben a WiFi-ciklusban mar megnezte | sikertelen probak

static const esp_partition_t* klHol() {
  const esp_partition_t* p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_COREDUMP, NULL);
  return p && p->size >= 0x10000 ? p : nullptr;
}
static uint32_t klCrc(const void* p, size_t n, uint32_t c = 0) {
  c = ~c; const uint8_t* b = (const uint8_t*)p;
  while (n--) { c ^= *b++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320UL & (0UL - (c & 1))); }
  return ~c;
}
// a kamerak sorszama megvaltozik -> ami sorszamot jegyzett meg, azt el kell felejteni
static void klAllit(const Kamera* k, int db) { aktKamera = -1; elhagyott = -1; skElhKam = -1; nkKovDb = 0; KAMERAK = k; KAMERA_DB = db; }
static void klBeepitett() { klFej = {}; klAllit(KAMERAK_BE, KAMERA_BE_DB); }

bool klBetolt() {                                        // a tarolt lista ellenorzese; hibanal a beepitett marad
  klBeepitett();
  const esp_partition_t* p = klHol(); if (!p) { Serial.println("Kameralista: nincs hely a tarolasra, a beepitett el."); return false; }
  static esp_partition_mmap_handle_t h; const void* m = nullptr;      // iras utan ujra kell kepezni, kulonben a regi tartalom latszhat
  if (klMem) { esp_partition_munmap(h); klMem = nullptr; }
  if (esp_partition_mmap(p, 0, 0x10000, ESP_PARTITION_MMAP_DATA, &m, &h) != ESP_OK) { Serial.println("Kameralista: mmap hiba, a beepitett el."); return false; }
  klMem = (const uint8_t*)m;
  KlFej f; if (esp_partition_read(p, 0xF000, &f, sizeof f) != ESP_OK || f.jel != KL_JEL) return false;
  if (f.fejCrc != klCrc(&f, offsetof(KlFej, fejCrc)) || f.db < (uint32_t)KL_MIN || f.db > (uint32_t)KL_MAX || (f.hely & 4095) || f.hely + f.db * sizeof(Kamera) > 0xF000
      || klCrc(klMem + f.hely, f.db * sizeof(Kamera)) != f.crc) { Serial.println("Kameralista: a tarolt lista serult -> a beepitett el, ujra letoltom."); return false; }
  klFej = f; klAllit((const Kamera*)(klMem + f.hely), f.db);
  return true;
}
void klKiir() {
  Serial.printf("Kameralista: %d hely, %s%s%s\n", KAMERA_DB, klFej.jel ? "letoltott, datum: " : "beepitett, datum: ", klFej.jel ? klFej.nev : KAMERA_FORRAS,
                klFej.hibas ? (", kihagyott hibas sor: " + String(klFej.hibas)).c_str() : "");
}

// egy sor -> kamera. 1 = jo, 0 = ures / megjegyzes, -1 = hibas
static int klSor(const char* s, Kamera& k) {
  while (*s == ' ' || *s == '\t') s++;
  if (!*s || *s == '#') return 0;
  double v[4] = { 0, 0, 0, -1 }; int n = 0;
  while (n < 4) {
    char* e; double x = strtod(s, &e);
    if (e == s) { if (n == 3) { while (*s == ' ') s++; if (!*s || *s == ',') break; } return -1; }   // az irany uresen is maradhat
    if (!isfinite(x)) return -1;
    v[n++] = x; s = e; while (*s == ' ' || *s == '\t') s++;
    if (*s == ',') { s++; continue; }
    if (*s) return -1;
    break;
  }
  if (n < 3 || v[0] < 34 || v[0] > 72 || v[1] < -25 || v[1] > 45 || v[2] < 0 || v[2] > 150 || v[3] < -1 || v[3] > 359) return -1;
  if (v[2] != floor(v[2]) || v[3] != floor(v[3])) return -1;
  memset(&k, 0, sizeof k);                               // a kitolto bajtok is szamitanak az ellenorzoosszegbe
  k.lat = (int32_t)lround(v[0] * 1e6); k.lon = (int32_t)lround(v[1] * 1e6); k.maxspeed = (uint8_t)v[2]; k.irany = (int16_t)v[3];
  return 1;
}
// a letoltes gyujtoje: darabonkent foglal, hogy ne kelljen egyben nagy szabad memoria
struct KlGyujto {
  Kamera* t[KL_MAX / KL_TOMB + 1] = {}; int db = 0, hibas = 0, hossz = 0; bool tele = false, hosszu = false; char s[200]; char nev[32] = "";
  ~KlGyujto() { for (Kamera* x : t) free(x); }
  void sor() {
    s[hossz] = 0; hossz = 0; hosszu = false;
    char* p = s; if (!memcmp(p, "\xEF\xBB\xBF", 3)) p += 3;
    if (!strncmp(p, "# datum:", 8)) { p += 8; while (*p == ' ') p++; int i = 0; for (; *p && i < 31; p++) if (*p >= ' ' && *p < 127 && *p != '"' && *p != '\\') nev[i++] = *p; nev[i] = 0; return; }
    Kamera k; int r = klSor(p, k);
    if (r < 0) { if (++hibas <= 5) Serial.printf("Kameralista: hibas sor, kimarad: %s\n", p); }
    if (r <= 0) return;
    if (db >= KL_MAX) { tele = true; return; }
    Kamera*& b = t[db / KL_TOMB]; if (!b && !(b = (Kamera*)malloc(KL_TOMB * sizeof(Kamera)))) { tele = true; return; }
    b[db++ % KL_TOMB] = k;
  }
  void be(const uint8_t* b, int n) {                     // a 199 karakternel hosszabb sor vege (megjegyzes) elveszhet
    while (n--) { char c = *b++; if (c == '\n') sor(); else if (c != '\r' && hossz < (int)sizeof s - 1) s[hossz++] = c; }
  }
  void vege() { if (hossz) sor(); }
  bool jo() const { return !tele && db >= KL_MIN && hibas <= db / 20; }
};
static bool klMent(KlGyujto& g, const String& etag) {
  const esp_partition_t* p = klHol(); if (!p) return false;
  uint32_t meret = g.db * sizeof(Kamera), hely = 0xF000 - ((meret + 4095) & ~4095UL);
  klBeepitett();                                         // iras kozben a beepitett el
  if (esp_partition_erase_range(p, hely, 0x10000 - hely) != ESP_OK) return false;
  KlFej f; memset(&f, 0, sizeof f); f.jel = KL_JEL; f.db = g.db; f.hely = hely; f.hibas = g.hibas;
  for (int i = 0; i < g.db; i += KL_TOMB) {
    uint32_t n = min(KL_TOMB, g.db - i) * sizeof(Kamera);
    if (esp_partition_write(p, hely + i * sizeof(Kamera), g.t[i / KL_TOMB], n) != ESP_OK) return false;
    f.crc = klCrc(g.t[i / KL_TOMB], n, f.crc);
  }
  strlcpy(f.etag, etag.length() < sizeof f.etag ? etag.c_str() : "", sizeof f.etag); strlcpy(f.nev, g.nev[0] ? g.nev : "?", sizeof f.nev);
  f.fejCrc = klCrc(&f, offsetof(KlFej, fejCrc));
  if (esp_partition_write(p, 0xF000, &f, sizeof f) != ESP_OK) return false;     // a fejlec utoljara: csak a kesz lista ervenyes
  return klBetolt();
}

// GitHub: valtozott-e a lista? true = megnezte (akar volt uj, akar nem), false = nem sikerult, ujra kell probalni
bool kameraFrissites() {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (!klHol()) return true;
  WiFiClientSecure kl; kl.setInsecure(); HTTPClient h; h.setTimeout(GH_TIMEOUT); h.setReuse(false);
  KlGyujto* g = new (std::nothrow) KlGyujto; if (!g) return false;
  String etag; bool kesz = false, ujra = true;
  if (h.begin(kl, GH_KAMERAK)) {
    const char* fk[] = { "ETag" }; h.collectHeaders(fk, 1);
    if (klFej.jel && klFej.etag[0]) h.addHeader("If-None-Match", klFej.etag);
    int kod = h.GET(), meret = h.getSize();
    if (kod == 304) { Serial.println("Kameralista: nem valtozott, nincs letoltes."); ujra = false; }
    else if (kod == 404) { Serial.println("Kameralista: a GitHubon nincs lista."); ujra = false; }
    else if (kod != 200 || meret <= 0 || meret > 600000) Serial.printf("Kameralista: letoltesi hiba (%d, %d bajt)\n", kod, meret);
    else {
      etag = h.header("ETag"); Serial.printf("Kameralista: UJ LISTA, letoltes (%d bajt)...\n", meret);
      WiFiClient* s = h.getStreamPtr(); uint8_t b[512]; int van = 0; uint32_t t = millis();
      while (van < meret && millis() - t < 15000) {
        int n = s->available(); if (n <= 0) { delay(2); continue; }
        n = s->readBytes(b, min(n, min((int)sizeof b, meret - van))); if (n <= 0) continue;
        g->be(b, n); van += n; t = millis();
      }
      kesz = van == meret; if (!kesz) Serial.println("Kameralista: a letoltes megszakadt, a regi lista marad.");
    }
  }
  h.end();
  if (kesz) {
    g->vege(); ujra = false;
    if (!g->jo()) Serial.printf("Kameralista: ELUTASITVA (%d jo, %d hibas sor%s), a regi lista marad.\n", g->db, g->hibas, g->tele ? ", tul sok" : "");
    else if (!klMent(*g, etag)) { Serial.println("Kameralista: irasi hiba, a beepitett lista el."); ujra = true; }
    else klKiir();
  }
  delete g; return !ujra;
}
