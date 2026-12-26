// sw.js - eltárolja az oldalt a telefonon, így internet és tempomat nélkül is megnyílik.
const TAR = "tempomat-3cd5cba406", FAJLOK = ["./", "ikon.png", "app.webmanifest"];
self.addEventListener("install", e => e.waitUntil(caches.open(TAR).then(c => c.addAll(FAJLOK.map(f => new Request(f, { cache: "reload" })))).then(() => self.skipWaiting())));
self.addEventListener("activate", e => e.waitUntil(caches.keys().then(k => Promise.all(k.filter(x => x.startsWith("tempomat-") && x != TAR).map(x => caches.delete(x)))).then(() => self.clients.claim())));
// Mindig a tárolt példányt adja; új változat a következő megnyitáskor jelenik meg.
self.addEventListener("fetch", e => { if (e.request.method != "GET" || new URL(e.request.url).origin != location.origin) return;
  e.respondWith(caches.open(TAR).then(c => c.match(e.request.mode == "navigate" ? "./" : e.request)).then(v => v || fetch(e.request))); });
