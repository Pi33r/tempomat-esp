// sajatkam_muv.h - 36: mit jelent a dupla koppintas / a CRUISE hosszu nyomasa (a loop() hivja)
//   1. egy jelzett traffipax elott legfeljebb 5 mp-cel (es legalabb 100 m-en belul), vagy a mellette elhaladas utan 12 mp-ig:
//      az a hely kikapcsol ("nincs ott"). 36.1: ha kozben mar a kovetkezo jelez, 5 mp-ig meg az elhagyott szamit
//   2. kikapcsolt helynel (40 m-en belul): visszakapcsol
//   3. mashol: uj traffipax. Ahol 40 m-en belul mar van elo, ott nem vesz fel masodikat.
//   LED (a Nano rajzolja): felveve / visszakapcsolva 1 hosszu narancs, kikapcsolva 2 hosszu narancs, nem sikerult 1 hosszu piros.
//   60 mp-ig visszavonhato ("kv").
#pragma once
const unsigned long SK_ELHALADT_MS = 12000, SK_ELSOBB_MS = 5000;
static struct { char mit; uint32_t id; unsigned long t; uint16_t sorsz; } skMuv = { 0, 0, 0, 0 };   // utolso: 'f' felveve, 'k' kikapcsolva, 'v' visszakapcsolva
static SkRejt skVisszaR;                                 // 36.1: az utoljara visszakapcsolt listas hely, a visszavonashoz
static unsigned long skJelT = 0; static int skJelDb = 0; static char skJelSzin = 'o';
int skElhKam = -1; unsigned long skElhT = 0;             // az utoljara elhagyott, valoban mellette elhaladt kamera (ertekel() irja)

static void skJelez(char szin2, int db) { skJelSzin = szin2; skJelDb = db; skJelT = millis(); if (!skJelT) skJelT = 1; }
// a nanoKuld() elott: 0 = nincs sajat jelzes, 1 = vilagit, 2 = szunet
int skJelFazis() {
  if (!skJelT) return 0;
  unsigned long t = millis() - skJelT;
  if (t >= (unsigned long)skJelDb * 1200) { skJelT = 0; return 0; }
  return t % 1200 < 800 ? 1 : 2;
}
char skJelSzin2() { return skJelSzin; }
static void skUjraSzamoz() { aktKamera = -1; elhagyott = -1; skElhKam = -1; nkKovDb = 0; }     // a sorszamok valtozhattak
static const char* skMuvVege(const char* e, char mit, uint32_t id) {
  if (e) { skJelez('r', 1); return e; }
  skMuv.mit = mit; skMuv.id = id; skMuv.t = millis(); skMuv.sorsz++;
  skJelez('o', mit == 'k' ? 2 : 1);
  Serial.printf("Traffipax: %s (#%lu)\n", mit == 'f' ? "FELVEVE" : mit == 'k' ? "KIKAPCSOLVA" : "VISSZAKAPCSOLVA", (unsigned long)id);
  return nullptr;
}
const char* skKoppint() {
  if (egysKi) return "Az egység ki van kapcsolva.";
  if (!fix || millis() - utolsoFix > 3000) return skMuvVege("Nincs GPS-jel, nem tudom, hol vagyunk.", 0, 0);
  uint32_t ido = sim ? 0 : gpsIdo, id = 0;
  // 1. a jelzett vagy epp elhagyott
  int cel = -1;
  if (skElhKam >= 0 && skElhKam < kamDb() && millis() - skElhT <= (aktKamera >= 0 ? SK_ELSOBB_MS : SK_ELHALADT_MS)) cel = skElhKam;
  else if (aktKamera >= 0 && tavolsag(lat, lon, kLat(aktKamera), kLon(aktKamera)) <= fmaxf(100.0f, sebKmh / 3.6f * 5)) cel = aktKamera;
  if (cel >= 0 && !kamKi(cel)) {
    const char* e = skKikapcsol(cel, ido, id);
    skUjraSzamoz(); return skMuvVege(e, 'k', id);
  }
  // 2-3. van-e itt valami
  int32_t la = (int32_t)lround(lat * 1e6), lo = (int32_t)lround(lon * 1e6); int elo = -1, kik = -1;
  for (int i = 0; i < kamDb(); i++) {
    const Kamera& k = kam(i); if (labs(k.lat - la) > 400 || labs(k.lon - lo) > 800 || tavolsag(lat, lon, kLat(i), kLon(i)) > 40) continue;
    if (kamKi(i)) kik = i; else elo = i;
  }
  if (elo >= 0) return skMuvVege("Itt már van traffipax a listában.", 0, 0);
  if (kik >= 0) {
    if (kik >= KAMERA_DB) id = sk[kik - KAMERA_DB].id; else for (int k = 0; k < skRDb; k++) if (skIllik(skR[k], KAMERAK[kik])) { id = skR[k].id; skVisszaR = skR[k]; }
    const char* e = skVissza(id); skUjraSzamoz(); return skMuvVege(e, 'v', id);
  }
  const char* e = skFelvesz(lat, lon, sebKmh, irany, ido);
  if (!e) { id = sk[skDb - 1].id; if (aktKamera < 0) elhagyott = kamDb() - 1; }         // most mellette vagyunk: 1 km-en belul ne jelezzen ra
  return skMuvVege(e, 'f', id);
}
const char* skVisszavon() {
  if (!skMuv.mit || millis() - skMuv.t > 60000) return "Ezt már csak a Felvett traffipaxok fülön állíthatod.";
  const char* e; uint32_t id = skMuv.id;
  if (skMuv.mit == 'f') e = skTorol(id);
  else if (skMuv.mit == 'k') e = skVissza(id);
  else { int i = skHol(id); e = "Ezt már csak a Felvett traffipaxok fülön állíthatod.";      // visszakapcsolas visszavonasa
         if (i >= 0) e = skKikapcsol(KAMERA_DB + i, sk[i].ido, id);
         else if (skVisszaR.id == id) e = skRejtVissza(skVisszaR); }                         // 36.1: a lista helye
  if (!e) { skMuv.mit = 0; skMuv.sorsz++; }
  skUjraSzamoz(); return e;
}
