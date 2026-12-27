// =============================================================================
// osszesito.h - osszes km, ido, rekordok, szamlalok es traffipax-naplo (ESP_traffipax_30-tol)
// Claude (chat), 2026-12-26. Terv: ESP_traffipax_30 OSSZEFESULT 2026-12-25_7, 4-6. pont.
//
// SZAMOLAS (200 ms-onkent, a loop()-bol)
//   * Minden meter beleszamit (a "Legrovidebb ut" csuszka erre nem vonatkozik). A km a GPS altal mert SEBESSEGBOL jon,
//     nem a poziciok kulonbsegebol, igy allva nem gyulik. GPS-jel nelkul a Nano CAN-sebessege szamit, ha kuldi.
//   * Haladas: 2 km/h-tol. Jelvesztes utan 10 percig az utolso allapot szamit, utana allas.
//   * "Ut": a 3 oranal rovidebb megallas nem vagja kette. Az utak szama es a leghosszabb ut csak a "Legrovidebb ut" folott szamol.
//   * Szimulalt menet nem szamit bele.
// MENTES: NVS "ossz", ket peldany felvaltva ("a" / "b"), sorszammal es CRC32-vel; betolteskor az ujabb ep nyer.
//   Megallaskor (3 mp utan), allva 5 percenkent, ujrainditas elott. Menet kozben NEM ir: ha menet kozben megy el az aram,
//   az utolso megallas ota megtett km hianyzik.
// TRAFFIPAX-NAPLO: az utolso 100 elhaladas, 5 x 20-as darabokban ("n0".."n4"), csak a valtozott darabot irja.
//   Mert sebesseg: a kamerahoz legkozelebbi ponttol VISSZAFELE 40 m-en mert legnagyobb. Piros: ugyanazzal a turessel, mint a lampa.
//   Csak az egysegen es a telefonon van meg: a Google-nak es a nyilvanos taroloba nem kerul.
// =============================================================================
#pragma once
const uint32_t OSSZ_JEL = 0x314F5454UL;                  // "TTO1"
const float    OSSZ_MOZOG = 2.0f;                        // km/h
const uint32_t OSSZ_JELVESZT_MS = 600000;
const int      NK_MAX = 100, NK_DARAB = 20;
const float    NK_KOZEL_M = 60, NK_MER_M = 40, NK_TOVABB_M = 25;

struct __attribute__((packed)) OsszAdat {
  uint32_t jel, sorsz, kezd;                             // kezd: mikortol szamol (UTC)
  uint32_t mOssz, mEv, mHo, mNap, mA, mB;                // meter
  uint32_t sHalad, sAll, sUzem;                          // masodperc
  uint32_t ev, ho, nap;                                  // helyi: ev | ev*12+honap-1 | 1970-tol nap
  uint32_t vMax, vMaxI; int32_t csucs; uint32_t csucsI, emel;
  uint32_t hutM, hutI, hnapM, hnapI, utDb, napDb;
  uint32_t utM, utI, utKezd; uint8_t utSzam, napSzam;    // a folyamatban levo ut / nap
  uint8_t nkFej, nkDb; uint32_t kz, kp, ki;              // naplo: kovetkezo hely, darab | zold, piros, ismeretlen hatar
  uint32_t crc;
};
struct __attribute__((packed)) NkSor { uint32_t ido; int32_t la, lo; uint8_t seb, hatar, jelzo, ures; };   // jelzo: 1 piros, 2 a kamera iranya ismeretlen
static_assert(sizeof(NkSor) == 16, "osszesito: meret");
OsszAdat ossz; NkSor nkSor[NK_MAX];
static SemaphoreHandle_t osszZar = xSemaphoreCreateMutex();        // a weboldal szala masolatot ker
struct OsszZaro { OsszZaro() { xSemaphoreTake(osszZar, portMAX_DELAY); } ~OsszZaro() { xSemaphoreGive(osszZar); } };
static uint8_t nkPiszkos = 0; static bool osszPiszkos = false;
static MenetMagas osszMg; static float osszMgFel = 0;

static uint32_t osszCrc(const void* p, size_t n) {
  uint32_t c = 0xFFFFFFFFUL; const uint8_t* b = (const uint8_t*)p;
  while (n--) { c ^= *b++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320UL & (0UL - (c & 1))); }
  return ~c;
}
static bool osszJo(const OsszAdat& a) { return a.jel == OSSZ_JEL && a.crc == osszCrc(&a, sizeof a - 4) && a.nkFej < NK_MAX && a.nkDb <= NK_MAX; }
static void osszUres() { memset(&ossz, 0, sizeof ossz); ossz.jel = OSSZ_JEL; ossz.csucs = -32768; }

// UTC -> magyar ido (nyari: marcius utolso vasarnap 01:00 UTC - oktober utolso vasarnap 01:00 UTC)
static void osszDatum(uint32_t t, int& ev, int& ho, int& nap) {
  char s[24]; menetIdoSzoveg(t, s, sizeof s); sscanf(s, "%d-%d-%d", &ev, &ho, &nap);
}
static uint32_t osszUtVas(int ev, int ho) { uint32_t t = menetUtc(ev, ho, 31, 1, 0, 0); return t - ((t / 86400 + 4) % 7) * 86400UL; }   // 1970-01-01 csutortok
uint32_t osszHelyi(uint32_t t) {
  int ev, ho, nap; osszDatum(t, ev, ho, nap);
  return t + (t >= osszUtVas(ev, 3) && t < osszUtVas(ev, 10) ? 7200 : 3600);
}

void osszBetolt() {
  OsszAdat a, b; memset(&a, 0, sizeof a); memset(&b, 0, sizeof b);
  pref.begin("ossz", true);
  if (pref.getBytesLength("a") == sizeof a) pref.getBytes("a", &a, sizeof a);
  if (pref.getBytesLength("b") == sizeof b) pref.getBytes("b", &b, sizeof b);
  memset(nkSor, 0, sizeof nkSor);
  for (int i = 0; i < NK_MAX / NK_DARAB; i++) { char k[4]; snprintf(k, sizeof k, "n%d", i); if (pref.getBytesLength(k) == NK_DARAB * sizeof(NkSor)) pref.getBytes(k, nkSor + i * NK_DARAB, NK_DARAB * sizeof(NkSor)); }
  pref.end();
  bool ja = osszJo(a), jb = osszJo(b);
  if (ja && (!jb || a.sorsz > b.sorsz)) ossz = a; else if (jb) ossz = b; else osszUres();
  Serial.printf("Osszesito: %.1f km, %lu ut, naplo: %d kamera%s\n", ossz.mOssz / 1000.0, (unsigned long)ossz.utDb, ossz.nkDb, ja || jb ? "" : " (nullarol indul)");
}
bool osszMent(const char* miert) {                       // csak allva hivjuk
  if (!osszPiszkos && !nkPiszkos) return true;
  bool jo = true; OsszAdat a; uint8_t pk; uint32_t t0 = millis();
  { OsszZaro z; ossz.sorsz++; ossz.crc = osszCrc(&ossz, sizeof ossz - 4); a = ossz; pk = nkPiszkos; nkPiszkos = 0; osszPiszkos = false; }
  pref.begin("ossz", false);
  for (int i = 0; i < NK_MAX / NK_DARAB; i++) if (pk & (1 << i)) { char k[4]; snprintf(k, sizeof k, "n%d", i); if (pref.putBytes(k, nkSor + i * NK_DARAB, NK_DARAB * sizeof(NkSor)) == 0) jo = false; }
  if (pref.putBytes(a.sorsz & 1 ? "a" : "b", &a, sizeof a) != sizeof a) jo = false;
  pref.end();
  if (!jo) { osszPiszkos = true; nkPiszkos |= pk; }
  if (!jo || pk) Serial.printf("Osszesito: mentes (%s) %lu ms%s\n", miert, (unsigned long)(millis() - t0), jo ? "" : " - IRASI HIBA");
  return jo;
}
// mit: 0 = A, 1 = B, 2 = minden (a traffipax-naplo is marad kulon), 3 = traffipax-naplo
void osszNullaz(int mit) {
  { OsszZaro z;
    if (mit == 0) ossz.mA = 0;
    else if (mit == 1) ossz.mB = 0;
    else if (mit == 2) { OsszAdat r = ossz; osszUres(); ossz.sorsz = r.sorsz; ossz.nkFej = r.nkFej; ossz.nkDb = r.nkDb; ossz.kz = r.kz; ossz.kp = r.kp; ossz.ki = r.ki; osszMg = MenetMagas(); osszMgFel = 0; }
    else { ossz.nkFej = ossz.nkDb = 0; ossz.kz = ossz.kp = ossz.ki = 0; memset(nkSor, 0, sizeof nkSor); nkPiszkos = 0x1F; }
    osszPiszkos = true; }
  osszMent("nullazas");
}

// ---------------- traffipax-naplo ----------------
struct NkKov { int i; float mn; double mnU; bool kesz; };           // egy kovetett kamera
static NkKov nkKov[8]; static int nkKovDb = 0;
static struct { int32_t u; float v; } nkMinta[160]; static int nkMintaFej = 0, nkMintaDb = 0;   // 1 m-es lepesekben: ut, legnagyobb sebesseg
static double nkUt = 0, nkUtolsoU = -1e9;
static void nkFelvesz(int i, float v, uint32_t ido) {
  int h = KAMERAK[i].maxspeed; bool pir = h && v > h + TURES + 1.0f;
  NkSor& s = nkSor[ossz.nkFej]; s = { ido, KAMERAK[i].lat, KAMERAK[i].lon, (uint8_t)(v > 255 ? 255 : v + 0.5f), (uint8_t)h, (uint8_t)((pir ? 1 : 0) | (KAMERAK[i].irany < 0 ? 2 : 0)), 0 };
  nkPiszkos |= 1 << (ossz.nkFej / NK_DARAB); osszPiszkos = true;
  ossz.nkFej = (ossz.nkFej + 1) % NK_MAX; if (ossz.nkDb < NK_MAX) ossz.nkDb++;
  if (!h) ossz.ki++; else if (pir) ossz.kp++; else ossz.kz++;
  Serial.printf("Naplo: kamera #%d, hatar %d, legnagyobb az utolso 40 m-en: %.0f km/h -> %s\n", i, h, v, !h ? "ismeretlen hatar" : pir ? "PIROS" : "zold");
}
static void nkLepes(double la, double lo, float kmh, float m, uint32_t ido) {
  nkUt += m; int32_t u = (int32_t)floor(nkUt);
  if (nkMintaDb && nkMinta[nkMintaFej].u == u) { if (kmh > nkMinta[nkMintaFej].v) nkMinta[nkMintaFej].v = kmh; }
  else { nkMintaFej = (nkMintaFej + 1) % 160; nkMinta[nkMintaFej].u = u; nkMinta[nkMintaFej].v = kmh; if (nkMintaDb < 160) nkMintaDb++; }
  int32_t a = (int32_t)lround(la * 1e6), b = (int32_t)lround(lo * 1e6);
  for (int i = 0; i < KAMERA_DB; i++) {                             // uj kamera a kozelben (kb. 80 m-es negyzet)
    if (labs(KAMERAK[i].lat - a) > 720 || labs(KAMERAK[i].lon - b) > 1100) continue;
    bool van = false; for (int k = 0; k < nkKovDb; k++) if (nkKov[k].i == i) van = true;
    if (van || !iranyunkbaMer(i)) continue;
    if (nkKovDb == 8) { int r = 0; for (int k = 0; k < 8; k++) if (nkKov[k].kesz) { r = k; break; } nkKov[r] = nkKov[--nkKovDb]; }
    nkKov[nkKovDb++] = { i, 1e9f, 0, false };
  }
  for (int k = 0; k < nkKovDb; k++) {
    NkKov& c = nkKov[k]; float d = tavolsag(la, lo, kLat(c.i), kLon(c.i));
    if (d < c.mn) { c.mn = d; c.mnU = nkUt; }
    if (!c.kesz && d > c.mn + NK_TOVABB_M) {
      c.kesz = true;
      if (c.mn < NK_KOZEL_M && c.mnU - nkUtolsoU > NK_KOZEL_M) {    // ugyanazon a helyen ket kamera-bejegyzes: csak egyszer
        float v = 0; for (int j = 0; j < nkMintaDb; j++) { auto& s = nkMinta[(nkMintaFej - j + 160) % 160]; if (s.u <= c.mnU && s.u + 1 >= c.mnU - NK_MER_M && s.v > v) v = s.v; }
        nkUtolsoU = c.mnU; nkFelvesz(c.i, v, ido);
      }
    }
    if (d > 1000) { nkKov[k] = nkKov[--nkKovDb]; k--; }
  }
}

// ---------------- osszesito ----------------
static void osszNapValt(uint32_t ido) {
  static uint32_t jelolt = 0; static int hany = 0;
  uint32_t h = osszHelyi(ido), n = h / 86400;
  if (n == ossz.nap) { hany = 0; return; }
  if (n != jelolt) { jelolt = n; hany = 0; }
  if (ossz.nap && ++hany < 10) return;                              // 2 mp-ig ugyanazt mondja: nem egyszeri hibas datum
  hany = 0; int ev, ho, nap; osszDatum(h, ev, ho, nap); uint32_t hn = ev * 12 + ho - 1;
  if ((uint32_t)ev != ossz.ev) ossz.mEv = 0;
  if (hn != ossz.ho) ossz.mHo = 0;
  ossz.ev = ev; ossz.ho = hn; ossz.nap = n; ossz.mNap = 0; ossz.napSzam = 0;
}
// van = friss GPS-pozicio; can = a Nano sebessege km/h, vagy -1; naploz = a traffipax-figyelmeztetes be van kapcsolva
void osszLepes(bool van, double la, double lo, float kmh, int can, uint32_t ido, int mag, int sat, bool szim, bool naploz) {
  static uint32_t tE = 0, tJel = 0, tMent = 0, tMozg = 0, tFix = 0; static bool mozg = false, menteni = false, fixVolt = false;
  static float mT = 0, vE[3] = { 0, 0, 0 }, mgUt = 0; static int mE[5], mDb = 0; static uint32_t msT = 0;
  uint32_t m = millis(), dt = tE ? m - tE : 0; tE = m;
  if (szim) { fixVolt = false; nkMintaDb = 0; nkKovDb = 0; return; }
  { OsszZaro z;
    bool idoJo = van && ido >= MENET_MIN_IDO;
    if (van && !fixVolt) { tFix = m; osszMg = MenetMagas(); osszMgFel = 0; mDb = 0; vE[0] = vE[1] = vE[2] = 0; nkMintaDb = 0; nkKovDb = 0; }
    fixVolt = van;
    float v = van ? kmh : can >= 0 ? (float)can : -1;
    if (v >= 0) { mozg = v >= OSSZ_MOZOG; tJel = m; } else if (m - tJel > OSSZ_JELVESZT_MS || !tJel) mozg = false;
    msT += dt; uint32_t s = msT / 1000; msT %= 1000;
    if (s) { ossz.sUzem += s; (mozg ? ossz.sHalad : ossz.sAll) += s; osszPiszkos = true; }
    if (idoJo) { osszNapValt(ido); if (!ossz.kezd) ossz.kezd = ido; }
    float lep = 0;
    if (v >= OSSZ_MOZOG) {
      lep = v / 3.6f * (dt > 1000 ? 1000 : dt) / 1000.0f; mT += lep; uint32_t e = (uint32_t)mT; mT -= e;
      if (idoJo) {
        if (!ossz.utI || ido > ossz.utI + MENET_EGYBEN_S || ido + 86400 < ossz.utI) { ossz.utM = 0; ossz.utSzam = 0; ossz.utKezd = ido; osszMg = MenetMagas(); osszMgFel = 0; }
        ossz.utI = ido;
      }
      ossz.mOssz += e; ossz.mEv += e; ossz.mHo += e; ossz.mNap += e; ossz.mA += e; ossz.mB += e; ossz.utM += e;
      if (!ossz.utSzam && ossz.utM >= (uint32_t)menetMinKm * 1000) { ossz.utSzam = 1; ossz.utDb++; }
      if (ossz.utSzam && ossz.utM > ossz.hutM) { ossz.hutM = ossz.utM; ossz.hutI = ossz.utKezd; }
      if (!ossz.napSzam && ossz.mNap >= 1000) { ossz.napSzam = 1; ossz.napDb++; }
      if (ossz.napSzam && ossz.mNap > ossz.hnapM) { ossz.hnapM = ossz.mNap; if (idoJo) ossz.hnapI = ido; }
      menteni = true; tMozg = m;
    }
    if (idoJo) {
      vE[0] = vE[1]; vE[1] = vE[2]; vE[2] = kmh; float k = fminf(vE[0], fminf(vE[1], vE[2]));     // 3 egymas utani meres erositi meg
      if (sat >= 4 && k >= ossz.vMax + 1) { ossz.vMax = (uint32_t)k; ossz.vMaxI = ido; }
      if (sat >= 5 && m - tFix > 30000 && mozg) {                   // a jel megszerzese utan a magassag meg beall
        mE[mDb % 5] = mag; mDb++; int k5 = mag; if (mDb >= 5) { for (int x : mE) if (x < k5) k5 = x; if (k5 > ossz.csucs) { ossz.csucs = k5; ossz.csucsI = ido; } }
        mgUt += lep; if (mgUt >= 70) { mgUt = 0; osszMg.be(mag); uint32_t d = (uint32_t)(osszMg.fel - osszMgFel); if (d) { ossz.emel += d; osszMgFel += d; } }
      }
      if (naploz) nkLepes(la, lo, kmh, lep, ido); else { nkMintaDb = 0; nkKovDb = 0; }
    }
  }
  if (!mozg && ((menteni && m - tMozg >= 3000) || (osszPiszkos && m - tMent >= 300000))) { menteni = false; tMent = m; osszMent("allunk"); }
}
