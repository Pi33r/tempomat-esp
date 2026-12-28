// =============================================================================
// kulsomem.h - kulso memoriachip (W25Q128JV, 16 MB, SPI): felismeres, proba (37-tol), iras / olvasas az utakhoz (38-tol)
// Claude (chat), 2026-12-28.
//
// BEOSZTAS: [ utak: a chip - 320 KB ][ az utak jegyzeke: 256 KB ][ proba helye: 64 KB ]
// ZARAS: a weboldal masik szal. Iras es torles CSAK a menetZar alatt; a weboldal olvasasa is.
//
// BEKOTES: CS = GPIO10 (10k a 3,3 V-ra), CLK = GPIO1, DI = GPIO7, DO = GPIO0, VCC = 3,3 V.
// PROBA (csak allva, gombra): azonosito 200-szor; az UTOLSO 64 KB torlese, ellenorzese, teleirasa veletlen mintaval,
//   ketszeri visszaolvasasa, meret-ellenorzes (nem fordul-e korbe a cimzes), majd ujra torles. A tobbi reszhez nem nyul.
//   Az utolso 64 KB kesobb is a proba helye marad: utat oda tenni TILOS.
// =============================================================================
#pragma once
#include <SPI.h>
#include <driver/gpio.h>
const int KM_CS = 10, KM_CLK = 1, KM_DI = 7, KM_DO = 0;
const uint32_t KM_BLOKK = 65536, KM_HZ = 10000000;
enum { KMP_NEM = 0, KMP_JO, KMP_NINCS, KMP_INGADOZIK, KMP_TORLES, KMP_IRAS, KMP_OLVASAS, KMP_MERET };   // a proba eredmenye
static SPIClass kmSpi(FSPI);
uint32_t kmId = 0, kmMeret = 0;                          // JEDEC-azonosito, bajt (0 = nincs vagy ismeretlen chip)
int kmEredm = KMP_NEM, kmHiba = 0; uint32_t kmTorlMs = 0, kmIrMs = 0, kmOlvMs = 0;

static void kmElo() { static unsigned long t = 0; if (millis() - t >= 200) { t = millis(); NANO.println("L 0 0"); } }   // a Nano kozben is kapjon uzenetet
static void kmBe()  { kmSpi.beginTransaction(SPISettings(KM_HZ, MSBFIRST, SPI_MODE0)); digitalWrite(KM_CS, LOW); }
static void kmKi()  { digitalWrite(KM_CS, HIGH); kmSpi.endTransaction(); }
static void kmPar(uint8_t p) { kmBe(); kmSpi.transfer(p); kmKi(); }
static uint8_t kmAll() { kmBe(); kmSpi.transfer(0x05); uint8_t s = kmSpi.transfer(0); kmKi(); return s; }
static uint32_t kmAzon() { kmBe(); kmSpi.transfer(0x9F); uint32_t a = kmSpi.transfer(0); a = a << 8 | kmSpi.transfer(0); a = a << 8 | kmSpi.transfer(0); kmKi(); return a; }
static void kmCim(uint8_t p, uint32_t c) { kmSpi.transfer(p); kmSpi.transfer(c >> 16); kmSpi.transfer(c >> 8); kmSpi.transfer(c); }
static bool kmVar(uint32_t ms) {                         // kesz-e az iras / torles
  uint32_t t0 = millis();
  while (kmAll() & 1) { if (millis() - t0 > ms) return false; kmElo(); if (millis() - t0 > 5) delay(1); else delayMicroseconds(50); }
  return true;
}
static bool kmIrhat() { kmPar(0x06); return (kmAll() & 3) == 2; }   // iras engedelyezve, es nem foglalt
static void kmOlvas(uint32_t c, uint8_t* b, int n) { kmBe(); kmCim(0x03, c); memset(b, 0, n); kmSpi.transfer(b, n); kmKi(); }
static bool kmTorol(uint32_t c) { if (!kmIrhat()) return false; kmBe(); kmCim(0xD8, c); kmKi(); return kmVar(3000); }
static bool kmTorol4(uint32_t c) { if (!kmIrhat()) return false; kmBe(); kmCim(0x20, c); kmKi(); return kmVar(1000); }   // 38: 4 KB
static bool kmLapIr(uint32_t c, const uint8_t* b) { if (!kmIrhat()) return false; kmBe(); kmCim(0x02, c); kmSpi.writeBytes(b, 256); kmKi(); return kmVar(20); }
static void kmMinta(uint32_t mag, int lap, uint8_t* b) {  // minden lap mas; a mag probankent veletlen
  uint32_t x = mag ^ (lap * 2654435761UL); if (!x) x = 1;
  for (int i = 0; i < 256; i += 4) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; memcpy(b + i, &x, 4); }
}
// 38: n bajt irasa (lapokra bontva) es visszaellenorzese
static bool kmIr(uint32_t c, const uint8_t* b, int n) {
  uint8_t e[64];
  for (int i = 0; i < n;) {
    int k = 256 - (int)((c + i) & 255); if (k > n - i) k = n - i;
    if (!kmIrhat()) return false;
    kmBe(); kmCim(0x02, c + i); kmSpi.writeBytes(b + i, k); kmKi(); if (!kmVar(20)) return false;
    i += k;
  }
  for (int i = 0; i < n; i += 64) { int k = n - i < 64 ? n - i : 64; kmOlvas(c + i, e, k); if (memcmp(e, b + i, k)) return false; }
  return true;
}
static bool kmEl() { for (int i = 0; i < 3; i++) if (kmAzon() == kmId) return true; return false; }   // 38: megvan-e meg a chip
static void kmVedelemKi() { if (kmAll() & 0x7C) { kmPar(0x50); kmBe(); kmSpi.transfer(0x01); kmSpi.transfer(0x00); kmKi(); delay(1); } }   // irasvedelem ki (a kovetkezo tapelvetelig)
static void kmKeres() {
  kmPar(0xAB); delayMicroseconds(50);                    // ha alvo modban lenne
  kmId = kmAzon(); int k = kmId & 0xFF; uint32_t gy = kmId >> 16;
  bool jo = gy != 0 && gy != 0xFF && k >= 0x14 && k <= 0x18;          // 1-16 MB (3 bajtos cimzes)
  kmMeret = jo ? 1UL << k : 0;
  if (kmMeret) kmVedelemKi();
}
void kmIndul() {
  pinMode(KM_CS, OUTPUT); digitalWrite(KM_CS, HIGH);
  kmSpi.begin(KM_CLK, KM_DO, KM_DI, -1); gpio_pullup_en((gpio_num_t)KM_DO);     // chip nelkul FF jon
  kmKeres();
  if (kmMeret) Serial.printf("Kulso memoria: %06lX, %lu MB\n", (unsigned long)kmId, (unsigned long)(kmMeret >> 20));
  else Serial.printf("Kulso memoria: nincs (%06lX)\n", (unsigned long)kmId);
}
static int kmProbaFut() {
  static uint8_t a[256], b[256]; kmHiba = 0; kmTorlMs = kmIrMs = kmOlvMs = 0;
  if (!kmMeret) kmKeres(); else if (!kmEl()) return KMP_NINCS;      // 38: menet kozben a meret nem valtozhat
  if (!kmMeret) return KMP_NINCS;
  for (int i = 0; i < 200; i++) if (kmAzon() != kmId) kmHiba++;
  if (kmHiba) return KMP_INGADOZIK;
  kmVedelemKi();
  const uint32_t c0 = kmMeret - KM_BLOKK, mag = esp_random(); uint32_t t = millis();
  if (!kmTorol(c0)) return KMP_TORLES;
  kmTorlMs = millis() - t;
  uint32_t e[2] = { 0, 0 };                              // ketszer olvassuk: ha masodszorra mashol hibas, akkor a vezetek zajos, nem a torles rossz
  for (int k = 0; k < 2; k++) for (int l = 0; l < 256; l++) { kmOlvas(c0 + l * 256, b, 256); for (int i = 0; i < 256; i++) if (b[i] != 0xFF) { kmHiba += !k; e[k] = e[k] * 31 + l * 256 + i + 1; } }
  if (e[0] != e[1]) return KMP_INGADOZIK;
  if (kmHiba) return KMP_TORLES;
  t = millis();
  for (int l = 0; l < 256; l++) { kmMinta(mag, l, a); if (!kmLapIr(c0 + l * 256, a)) return KMP_IRAS; kmElo(); }
  kmIrMs = millis() - t; t = millis();
  for (int k = 0; k < 2; k++) for (int l = 0; l < 256; l++) {
    kmMinta(mag, l, a); kmOlvas(c0 + l * 256, b, 256); kmElo();
    for (int i = 0; i < 256; i++) if (a[i] != b[i]) kmHiba++;
  }
  kmOlvMs = (millis() - t) / 2;
  if (kmHiba) return KMP_OLVASAS;
  kmMinta(mag, 0, a);                                    // a kiirtnal kisebb chipen a minta egy alacsonyabb cimen is ott lenne
  for (uint32_t m = kmMeret / 2; m > KM_BLOKK; m /= 2) { kmOlvas(c0 % m, b, 256); if (!memcmp(a, b, 256)) return KMP_MERET; }
  return kmTorol(c0) ? KMP_JO : KMP_TORLES;
}
void kmProba() {
  kmEredm = kmProbaFut();
  Serial.printf("Kulso memoria proba: %06lX, %lu MB, eredmeny %d, hibas %d, torles %lu, iras %lu, olvasas %lu ms\n", (unsigned long)kmId,
                (unsigned long)(kmMeret >> 20), kmEredm, kmHiba, (unsigned long)kmTorlMs, (unsigned long)kmIrMs, (unsigned long)kmOlvMs);
}
