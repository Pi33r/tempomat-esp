// =============================================================================
// ESP_traffipax_38_1 - 2026-12-28 (Claude, chat): kapcsolo a sajat cimre jovo levelhez (Bence kerese). Hozza a Google-program 4. valtozata kell.
// ESP_traffipax_38 - 2026-12-28 (Claude, chat): az utak a KULSO MEMORIACHIPRE kerulnek (a belso memoria a tartalek, ha a chip kiesik),
//   jegyzek a lezart utakrol, a telefonon honapokra bontott lista, a telefonra mentes csak az uj utakat viszi at.
// ESP_traffipax_37 - 2026-12-28 (Claude, chat): az utak tarolasa ujra mukodik (a 82 KB-nal nagyobb Nano-csomag mellett a 36.1-ig
//   csendben leallt): csomag 96 KB, utak 32 KB, a regi utak atmentve; ha megis all, az oldal kiirja. Uj: a kulso memoriachip
//   (W25Q128, GPIO10/1/7/0) felismerese es probaja a Rendszer fulon (kulsomem.h). A chipre meg nem ir utat.
// ESP_traffipax_36_1 - 2026-12-28 (Claude Code), JAVITAS: az elhagyott traffipax 5 mp-ig elsobbseget kap a mar jelzett kovetkezovel
//   szemben (Bence dontese); a "Megsem" a lista visszakapcsolt helyenel is mukodik; 10 km/h alatt is a valodi tavolsag szamit.
// ESP_traffipax_36 - 2026-12-27 (Claude, chat), Bence kerese: TRAFFIPAX FELVETELE A TELEFONROL (sajatkam.h).
//   Dupla koppintas az oldal barmely szovegen vagy ures helyen (gombon, csuszkan, beallitason, terkepen nem): felveszi a helyet, a
//   haladasi iranyt es a GPS-sebesseget, 50 m-es korrel. Rogton utana visszavonhato. Ugyanez a CRUISE gomb 1 mp-es nyomasaval is
//   megy (R4-Tempomat12: "NANO KAM"). Jelzett vagy epp elhagyott traffipaxnal ugyanez a mozdulat azt a helyet KIKAPCSOLJA. Uj ful: "Felvett traffipaxok" (hely terkepen, kor,
//   hatar, irany, torles; csak allva). A felvett pontok rogton jeleznek, csak ezen az egysegen vannak meg.
// ESP_traffipax_35_2 - 2026-12-27 (Claude, chat), JAVITAS (Bence elo probaja): a "Frissites keresese" gomb megbizhatobban inditja az
//   iPhone "Hotspot be" parancsat: rogton az ESP valasza utan (eddig megvart meg egy lekerdezest), es erintes kozben az oldal nem
//   rajzolja ujra magat. Csak az oldal valtozott. A 35_1 onalloan nem lett kiadva.
// ESP_traffipax_35_1 - 2026-12-27 (Claude, chat), JAVITAS (Bence elo probaja): bekapcsolt "Frissites menet kozben" mellett a
//   "Frissites keresese" gomb mozgas kozben is mukodik (eddig "Ez csak allo motornal megy." volt a valasz; a hiba a 32 ota benne volt).
//   A beepitett traffipaxlistaban is benne van Vacegres es Erdokertes, Fo ut 58.
// ESP_traffipax_35 - 2026-12-27 (Claude, chat): a 34.1 (kulon traffipaxlista) es a masik, ki nem adott 34-es (AZ EGYSEG
//   KIKAPCSOLASA, Bence dontese) osszefesulve. Parja: R4-Tempomat11.
//   Az allapotot a Nano tarolja, es a "T v..." sorban kuldi (" x1" = ki, " x0" = be; regebbi Nano: nincs x). Kikapcsolva az ESP nem
//   jelez kamerat, nem rogzit utat, nem szamol km-t / idot, nem ir traffipax-naplot, es utat sem kuld magatol. Megmarad: a sajat
//   halozat gyujtas utan 5 percig, a telefonos oldal es a frissites. Kapcsolas: "ki 1" / "ki 0" az oldalrol -> "B X1" / "B X0".
// ESP_traffipax_34_1 - 2026-12-27 (Claude, chat), Bence kerese: a traffipaxlista DATUMA is latszik az oldalon (kamerak.csv: "# datum:" sor).
//   A 34-es onalloan nem lett kiadva.
// ESP_traffipax_34 - 2026-12-27 (Claude, chat), Bence kerese: A TRAFFIPAXLISTA KULON FAJL (kameralista.h, GitHub: traffipax/kamerak.csv).
//   Uj kamerahoz nem kell uj ESP-program. Az ESP a sajat frissites-ellenorzese utan megnezi, valtozott-e a lista, es csak akkor tolti le.
//   Letoltes utan ujraindulas nelkul az uj lista el. Uj parancs: "kl" (a lista adatai), "kl torol" (vissza a beepitettre).
// ESP_traffipax_33_2 - 2026-12-27 (Claude, chat), Bence kerese: hianyzo trafibox: Iklad, Szabadsag ut - Otikerhazak utca
//   (kamerak.h, a lista vegen, 50 km/h, mindket iranybol jelez). Mas nem valtozott a 33_1-hez kepest.
// ESP_traffipax_33_1 - 2026-12-27 (Claude, chat), Bence kerese: INFOOLDAL a hotspot beallitasahoz iPhone-on
//   (Rendszer ful, a frissites alatt). Csak az oldal valtozott. A 33-as onalloan nem lett kiadva.
// ESP_traffipax_33 - 2026-12-27 (Claude, chat), Bence kerese: AZ IPHONE HOTSPOTJA A FRISSITES GOMBROL.
//   A "Frissites keresese" gomb (ha a telefonon be van kapcsolva) elinditja az iPhone "Hotspot be" nevu parancsat
//   (shortcuts://run-shortcut). A kapcsolo a telefon bongeszojeben tarolodik, az ESP-ben nem.
//   Kezzel inditott keresesnel az elso kereses 5 mp mulva indul, utana 12 mp-enkent (magatol inditva marad 3 / 20 mp).
//   VERZIOTORTENET az oldalon: a Rendszer fulon a program szamara koppintva (oldal.html: VZ). UJ KIADASNAL a VZ listat is bovitsd.
// ESP_traffipax_32_1 - 2026-12-27 (Claude, chat), Bence dontese: a "Frissites menet kozben" kapcsolo a NANORA is vonatkozik.
//   BE eseten a keres vegen " M" all ("FRISS KERES 1000 M"); az R4-Tempomat10-tol a Nano jaro motornal is enged, ha a tempomat es a
//   limiter ki van kapcsolva es az atkapcsolo hibatlan. Regebbi Nano-program tovabbra is csak allo motornal cserelodik.
//   Gyujtasraadaskor a kapcsolo magatol KI all (a sajat frissites utani ujraindulas megtartja).
// ESP_traffipax_32 - 2026-12-27 (Claude, chat), Bence kerese: KAPCSOLO "Frissites menet kozben" (Rendszer ful, alapbol KI).
//   BE: az ESP mozgo jarmunel is megnezi a GitHubot, letolt es frissul (kamerajelzes alatt tovabbra sem kezdi el).
//   A Nano cserejet valtozatlanul a NANO engedi: jaro motornal, forgo kereknel, bekapcsolt tempomatnal nem. Ahol nincs CAN
//   (autoban, asztalon), ott mozgas kozben is felmegy. Az ut automatikus kuldese mozgas kozben nem indul.
// ESP_traffipax_31 - 2026-12-27 (Claude Code), Bence kerese: ALVERZIO A NANO-PROGRAMNAL IS (mindenhol 9, 9.1, 10).
//   A nano/<UID>/verzio.txt-ben "9.1" is lehet; a telefonos oldal, a soros monitor es a "v" parancs is igy irja ki.
//   A csomagban es a bootloaderben (egesz szam) 9.1 = 901, 10 = 1000; a regi, 100 alatti szamok tovabbra is jok (8 = 8.0).
//   ELOBB ennek kell az ESP-n lennie, csak utana johet 9.1-es Nano-csomag (a 30.6 azt nem telepiti). Mas nem valtozott.
// ESP_traffipax_30_6 - 2026-12-27 (Claude, chat): az oldal ismeri a 30-as okot (R4-Tempomat5: a RES mas fokozatban nem indul).
// ESP_traffipax_30_5 - 2026-12-27 (Claude, chat): a limiter savja a fordulatszam-csik szine (--y): bekapcsolva folyamatos, tullepeskor villog.
// ESP_traffipax_30_4 - 2026-12-27 (Claude, chat): a nagy szam melletti "km/h" nem torik uj sorba (tulnyomott limiter; keskeny telefonon 100 km/h felett).
//   A bekapcsolt limiter savja sarga; ha 1 mp-ig legalabb 3 km/h-val a hatar felett megy (mint a LED), narancssargan villog.
// ESP_traffipax_30_3 - 2026-12-27 (Claude, chat): csak a telefonos oldal valtozott: a bekapcsolt limiter hatara is nagy szammal, zold savban.
// ESP_traffipax_30_2 - 2026-12-27 (Claude, chat): csak a telefonos oldal valtozott: a Muszerek ful kiirja a visszaallithato sebesseget
//   (RES, + gomb). A Nano a "T v..." sorban kuldi " s<km/h>" alakban (R4-Tempomat4-tol); regebbi Nanoval a sor nem jelenik meg.
// ESP_traffipax_30_1 - 2026-12-26 (Claude, chat): csak a telefonos oldal valtozott: lapozas a fulek kozott oldalra huzassal.
// ESP_traffipax_30 - 2026-12-26 (Claude, chat), terv: OSSZEFESULT 2026-12-25_7 + KIEGESZITES 2026-12-26_8 es _9:
//   * osszesito.h (uj): osszes / evi / havi / napi km, A es B szamlalo, haladas / allas / uzemido, rekordok, traffipax-naplo
//     (utolso 100, az utolso 40 m-en mert legnagyobb sebesseg), NVS-ben, ket peldanyban.
//   * szervizkonyv az egysegen (telefon.h, /szerviz).
//   * a beallitasok nem vesznek el (telefon.h: sorban allnak); az oldal kiirja, mit csinal eppen az ESP.
//   * amig telefon van a sajat halozaton, nem internetezik magatol; "Ut kuldese most".
//   * automatikus mentes a telefonra motorleallas utan (az oldal vegzi; kapcsolo: NVS tel/ment).
//   * a naplo pontja a rovid sebessegcsucsot is viszi; meri a leghosszabb loop()-kort es az okat ("v" parancs).
//   Google-program: 3. valtozat (az otthon vedelme legvonalban is); a kuldes formatuma NEM valtozott.
// ESP_traffipax_29_1 - 2026-12-26 (Claude, chat): KIS PROBA, csak a telefonos oldal valtozott (oldal.html), az ESP mukodese a 29-es. USB-n kerul fel.
//   * "Mentes a telefonra" (Rendszer ful, vagy a http://192.168.4.1/#ment cim): az oldal osszegyujti az allapotot es a tarolt
//     utakat, es atviszi a https://pi33r.github.io/tempomat-esp/ oldalra, a cim # utani reszeben. Ezt a bongeszo NEM kuldi el
//     a szervernek, az adat a telefonon marad. Halozatnev, jelszo es e-mail-cim nincs benne.
//   * a felugro szoveg nem fogja el az erintest (eltakarta a ketszer megnyomando gombokat).
//   * alverzio: a GitHub verzio.txt-ben "29.1" is lehet (29 < 29.1 < 29.2 < ... < 29.99 < 30). Az alverzio NEM tizedestort:
//     29.10 a 29.9 utan jon. A 29-es es regebbi program a tizedes reszt nem latja (a "29.1"-et 29-nek olvassa).
//   A 2026-12-25_7-es nagy terv a 30-asba kerul.
// ESP_traffipax_29 - 2026-12-25 (Claude, Pi-s Code), terv: TERV - ESP_traffipax_29 utvonal es megosztas 2026-12-25_3:
//   * legfeljebb 3 tovabbi e-mail-cim az Utvonal fulon (KI/BE, a "..." ablakban: sebesseg, pontok idopontja, menetido,
//     az ut elejenek / vegenek kihagyasa 50 m - 5 km); a cimek CSAK az NVS-ben ("cimek"). A fejlec 9. mezoje:
//     cim,jelzo,meter|... (jelzo: 1 seb, 2 ido, 4 menetido, 8 veg kihagyas, 16 eleje kihagyas). A regi Google-program
//     a 9. mezot figyelmen kivul hagyja. Uj Google-program: Tempomat_utvonal_Google_program_2.gs.
//   * GPS-ido (UTC) a JSON-ban ("gt"), a telefon szamolja helyi idore; a Muszerek fulon.
//   * pontok tavolsaga allithato (5-200 m, alap 70; NVS "tel"/"tav"); egyenesben ritkit (legfeljebb 5x, max. 500 m, ha az
//     ut 5 m-nel kevesebbet ter el), 15 km/h-s sebesseg- vagy 10 m-es magassagvaltozasnal uj pont; max_uri_handlers = 16.
//   * memoria: "Betelt a memoriabol: 43% (21 / 48 KB, meg kb. 150 km)"; "Korabbi utak" ful (/utak.json, /ut.csv|gpx?e=&u=);
//     szintemelkedes / ereszkedes / legkisebb-legnagyobb magassag (5 pontos atlag, 5 m-es kuszob, mint a Google-programban).
//   * javitas: 2024 elotti idopontu pont (pl. a 2000-es szimulacio) nem kerul a naplora, a mar tarolt ilyeneket a lista, a kuldes
//     es a rajz kihagyja. A terkepkep a levelben (Google) marad; kulso terkep a telefonon NEM kerult be.
// ESP_traffipax_28 - 2026-12-25 (Claude, chat): a muholdak szama NEM kell a fejlecbe, csak a GPS-sorban (Bence).
//   Ott mar jelkereses kozben is latszik. Minden mas valtozatlan a 27-hez kepest. (A 27-es nem kerult fel az ESP-re.)
// ESP_traffipax_27 - 2026-12-25 (Claude, chat): a telefonos oldalnak sajat ikonja van (ikon_png.h, /ikon.png), es a
//   fokepernyorol inditva teljes kepernyon, cimsor nelkul nyilik.
//   + csuszka (1-400 km): az ennel rovidebb utat nem kuldi el es nem mutatja (pl. arrebballas az udvaron).
//   + a muholdak szama az oldal fejleceben, minden fulon. Minden mas valtozatlan a 26-hoz kepest.
// ESP_traffipax_26 - 2026-12-24 (Claude, felhos Code), a 25 javitasai (Bence dontesei, uzenofal 22:50 / 22:52 / 22:55):
//   * a Nano-csomag atkuldese alatt a telefonos sajat halozat KI, utana vissza; elotte az oldal kiirja, hogy a Nano frissul;
//   * kikapcsolt kamerajelzes: NINCS uj LED-minta; az oldal tetejen allando figyelmezteto sav "Visszakapcsolas" gombbal
//     (minden fulon, menet kozben is mukodik), indulaskor soros sor; a KI allapot NVS-ben marad;
//   * letoltes es mentes: mentes alatt a letoltes gomb szurke, a szerver "foglalt"-at mond (az oldal ujraprobalja);
//     letoltes alatt a nem surgos mentes var (legfeljebb 30 mp, es amig a puffer nincs kozel tele);
//     a menetOlvas a pillanatkep utan nyitott szektort kihagyja (nem csonkul a letoltes).
// ESP_traffipax_25 - 2026-12-24 (Claude, chat): TELEFONOS OLDAL az ESP sajat WiFi-halozatan (telefon.h, oldal_html.h):
//   http://192.168.4.1 - muszerek, utvonal (GPX-letoltes), beallitasok, hibak, WiFi, rendszer. "ap" = nev + jelszo kiirasa.
//   A Nano-adatokhoz a tempomatprogramnak "T ..." sorokat kell kuldenie (lasd telefon.h); amig nem kuld, azok uresek.
//   + kapcsolok: automatikus kuldes, rogzites, kamerajelzes. + Code atnezesebol: 20 mp TLS-idotullepes, vesz-modban nincs
//   utvonalkuldes, allva nem rogzit vandorlo pontokat.
// ESP_traffipax_24 - 2026-12-24 (Claude, chat): PROBA - UTVONAL ROGZITESE az ESP memoriajaba + KULDES Google-ra (menetnaplo.h):
//   egyenesben 70 m-enkent, kanyarban 15 fokonkent egy pont; megallaskor (3 mp 0 km/h) mentes; a legregebbit irja felul.
//   Kuldes: WiFi-n, MINDIG a frissites-ellenorzes (es a Nano-frissites) UTAN, egy Google Apps Scriptnek -> Drive + e-mail.
//   Uj parancsok: "m" allapot, "mg" GPX a soros monitorra, "gs <webcim>|<kulcs>" beallitas, "mk" kuldes most.
//   (A 23-as nem lett kiadva.) Minden mas valtozatlan a 22-hoz kepest (jelzes, frissites, Nano).
// ESP_traffipax_22 - 2026-12-24 (Claude Code): "nanodfu" (dupla reset a diodan at) + a "TB DFU"-ra (A06) csend.
// ESP_traffipax_21 - 2026-12-23 (Claude Code): a "FRISS KERES" 30 helyett 10 mp-enkent (Bence dontese, chat 21:10).
// ESP_traffipax_20 - 2026-12-20 (Claude Code): GitHub-hibanal UJRAPROBALAS (chat 23:36; pl. telefonos hotspot, -11 =
//   HTTPC_ERROR_READ_TIMEOUT): a verzio.txt / traffipax.bin / Nano-csomag hibaja utan 5, 10, 20 mp szunettel ujra
//   (osszesen 4 proba), HTTP-idotullepes 15 mp; ha vegleg nem megy: egyertelmu soros uzenet, 1 HOSSZU NARANCS,
//   WiFi KI (a kovetkezo inditaskor ujra). Az ESP-bin hibajanal a 3 hosszu PIROS csak az utolso proba utan jon.
// ESP_traffipax_19 - 2026-12-20 (Claude Code): a Nano VISSZAALLASI PONTJA nem vesz el az ESP sajat frissitesekor
//   (chat 23:24): az ELOZO csomag a SPIFFS-teruletre kerul (128 KB, az ESP-OTA nem irja), es ha megis hianyzik,
//   a kovetkezo WiFi-s ellenorzeskor a GitHubrol potolja (tempomat.tpfw / elozo.tpfw / v<n>.tpfw, csak a jol
//   futonak ismert verzio) - lasd nano_frissito.h.
// ESP_traffipax_18 - 2026-12-20 (Claude Code): JAVITAS - hamis "lefagyas" -> VESZ-RESET a GitHub-letoltes alatt
//   (chat 23:04). A lefagyas-figyeles nem szamol, amig / mikozben az ESP maga blokkolt (+10 mp turelem),
//   a bajt-szintu eletjelet is nezi, es reset elott 3 mp-ig csendben hallgatozik - lasd nano_frissito.h.
// ESP_traffipax_17 - 2026-12-20 (Claude Code): UJ TERV - A NANO DONT A FRISSITESROL + VISSZAALLAS (lasd nano_frissito.h):
//   * fuggo Nano-csomag eseten 30 mp-enkent "FRISS KERES <v>"; a Nano "FRISS MEHET"-re maga ugrik a bootloaderbe,
//     az ESP reset NELKUL kuld; "FRISS MOST NEM" -> kesobb ujra. Regi (nem valaszolo) Nano-programhoz nem nyul.
//   * a 16-os 2. es 3. szabalya (sebesseg / nincs sebesseg -> diodas reset) MEGSZUNT; a dioda csak veszhelyzetben
//     (visszaallas, lefagyas); parositas a Nano "NANO ID" sorabol, reset nelkul.
//   * frissites utan figyeles (10 mp: NANO VER <uj>; 2 perc: ujraindulas / elnemulas) -> hiba eseten AUTOMATIKUS
//     VISSZAALLAS az utolso jol futo csomagra (3 piros, majd 3 zold); a hibas verziot nem probalja ujra.
//   * uj parancs: "nanov" (kezi visszaallas); "v" a jelentett verziot, az elozo csomagot es a figyelest is kiirja.
//   * PARJA A NANON: Nano_LED_traffipax_03 (nano_friss_fogado.h). Forditas: USB CDC On Boot: Enabled,
//     Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA).
// ESP_traffipax_16 - 2026-12-20 (Claude Code): a Nano-frissiteshez NEM kell GPS (Bence dontese) - lasd nano_frissito.h:
//   kuldheto, ha a Nano magatol a bootloaderben van (pl. dupla RESET; reset nelkul kuldjuk), vagy 30 mp ota
//   0 km/h-t jelent ("NANO SEB 0"), vagy nem jelent sebesseget (nincs CAN); TILOS, ha mozgast jelent / kamerajelzes.
//   FORDITAS: ESP32C3 Dev Module, USB CDC On Boot: Enabled, Partition: Minimal SPIFFS (1.9MB APP with OTA).
// ESP_traffipax_15 - 2026-12-20 (Claude Code): BIZTONSAGOS NANO-FRISSITES (lasd nano_frissito.h)
//   * a Nanohoz (reset / bootloader) CSAK BIZTOSAN ALLO jarmunel nyul: GPS-fix + < 3 km/h legalabb 30 mp-ig,
//     nincs kamerajelzes, es ha a Nano jelenti a kereksebesseget ("NANO SEB <km/h>"), az 0;
//     GPS nelkul (pl. garazsban) csak kezi jovahagyassal: "nanok" parancs;
//   * a letoltott Nano-csomag FUGGO marad (NVS), amig at nem ment -> tapvesztes utan WiFi NELKUL folytatja;
//   * a Nano "TB READY" sorabol a beirt verziot is atveszi (B resz 07: "... APP 1 VER n") -> ESP-csere
//     utan nincs felesleges ujratelepites; ha nincs parositva, maga parosit (allo jarmunel);
//   * jelzesek: ESP-frissites: gyors narancs / 3 hosszu narancs; Nano-frissites: gyors zold /
//     3 hosszu zold (az UJ Nano-programbol); sikertelen (barmelyik): 3 hosszu piros;
//   * Serial.setRxBufferSize(2048): az "atjaro" a regi (1024-es D-keretu) tempomat_fw.py-jal is mukodik.
//   * uj parancs: "nanok" (fuggo Nano-csomag atkuldese most, GPS-feltetel nelkul); "v" a fuggo csomagot is kiirja.
//   * PARJA A NANON: a bootloader B resze 07 (R4_Bootloader_Iro_07); a Nano-program: Nano_LED_traffipax_02
//     (az "L g/r 0" uzenetet mar ismeri); a tempomat-program kuldje majd: "NANO SEB <km/h>" (1 mp-enkent).
// ESP_traffipax_14 - 2026-12-19 (Claude): a laptopos tempomat_fw.py (info / kulcsbeiras / feltolt) MAGATOL atjarot nyit:
//   ha az USB-n megjon a bootloader-jelszo (ESC "TBOOT!" sor), az ESP reseteli a Nanot es atlatszo hidda valik
//   (nem kell elotte "atjaro"-t beirni, es az sem baj, ha a port megnyitasa ujrainditja az ESP-t).
// ESP_traffipax_13 - 2026-12-18 (Claude): + a NANO R4 FRISSITESE a GitHubrol, az ESP-n at (nano_frissito.h)
//   * a Nanon a sajat bootloader kell (Claude Code: "Nano R4 sajat bootloader (Claude)"), es a reset-vezetek
//     (ESP GPIO4 -> BAT54 -> Nano RST); az alairast / UID-ot / kivonatot a NANO ellenorzi, az ESP csak szallit;
//   * az ESP sajat GitHub-ellenorzese utan (ha nem frissult) megnezi a nano/<UID>/verzio.txt-t; ha ujabb,
//     letolti a nano/<UID>/tempomat.tpfw-t az ESP szabad OTA-teruletere, kikapcsolja a WiFi-t, es atkuldi;
//     hibanal meg 2-szer ujraprobalja; siker utan 3 hosszu narancs;
//   * uj parancsok: "nanoid" (egyszeri parositas: UID kiolvasasa), "atjaro" (laptop <-> Nano bootloader,
//     a tempomat_fw.py-nak: kulcsbeiras / info / feltolt), "nanof" (kezi Nano-ellenorzes); "v" a Nano adatait is kiirja.
// ESP_traffipax_12 - 2026-12-18 (Claude): A WIFI CSAK INDULAS UTAN EL, A FRISSITES ERDEKEBEN
//   * bekapcsolas utan max. 5 percig keres WiFi-t (a mentettek kozul a LEGEROSEBBRE csatlakozik);
//   * ha csatlakozott: megnezi a GitHubot (ha kell, frissit), utana a WiFi-t TELJESEN KIKAPCSOLJA;
//   * ha 5 perc alatt nem talalt ismert halozatot: KIKAPCSOLJA (a menet vegeig ki is marad);
//   * ha menet kozben csatlakozott: bekapcsolva marad, amig meg nem allsz es meg nem nezte a GitHubot;
//     ha a GitHub 3 probara sem erheto el: kikapcsol;
//   * "wifi" parancs: 10 percre bekapcsolja (pl. Arduino IDE-s WiFi-feltolteshez), "wifi ki" = azonnal ki;
//   * az allapotsor vegen latszik a WiFi allapota (KERES / CSATL. / KI).
// ESP_traffipax_10 - 2026-12-18 (Claude): WIFI-CSATLAKOZASKORI UJRAINDULAS elleni javitas + diagnosztika
//   * az adoteljesitmeny (8,5 dBm) mar a kereses/csatlakozas ELOTT be van allitva (eddig csak utana ->
//     az elso pillanatban teljes, 20 dBm-es adas -> feszultsegeses -> ujraindulas a SuperMinin)
//   * indulaskor kiirja az UJRAINDULAS OKAT, es az NVS-ben szamolja (feszultsegeses / osszeomlas / watchdog);
//     "v" parancs: verzio + utolso ok + szamlalok, "d0" = szamlalok nullazasa
//   * ha feszultsegeses miatt indult ujra, 10 mp-et var a WiFi inditasaval (nincs gyors ujraindulas-hurok)
// ESP_traffipax_08 - fix traffipax figyelmezteto a R4 lap PIROS/ZOLD LED-jevel
// Keszult: 2026-12-17 (Claude, chat). Elozmeny: ESP_traffipax_06 (a 07 csak 10 Hz-es tartalek volt).
// PARJA A NANON: Nano_LED_traffipax_02 (azt is fel kell tolteni - a "3 hosszu narancs" miatt).
// UJ az 06-hoz kepest:
//   * 10 km/h-NAL VAGY ALATTA NINCS JELZES (dugoban, lampanal, parkolasnal ne villogjon).
//     11 km/h felett jelez ujra; a mar jelzett kamera nem vesz el, ha csak lelassitottal.
//   * GITHUB-ELLENORZES CSAK WIFI-CSATLAKOZASKOR: nincs 30 perces idozito. Minden alkalommal,
//     amikor az ESP felcsatlakozik egy WiFi-re, egyszer megnezi a verzio.txt-t (par bajt).
//     Ha ott NEM nagyobb a szam, semmit nem tolt le. (Ha a verzio.txt nem erheto el,
//     5 perc mulva ujraprobalja, amig a WiFi megvan.)
//   * LETOLTES KOZBEN: suru narancs villogas. SIKERES FRISSITES UTAN: 3 hosszu narancs villanas
//     (az ujraindulas utan, ebbol tudod, hogy a frissites megtortent).
//   * kamerak.h: OSM + a rendorsegi (ORFK 2025-08) es a sajtoban kozolt Trafibox-helyek.
// (06: GPS 5 Hz (masodpercenkent 5 pozicio/sebesseg) es 115200 baud.)
//   Indulaskor a program beallitja az ATGM336H-t ($PCAS parancsok, nem mentve a modulba),
//   csak RMC + GGA sorokat ker; ha a modul nem valaszol, felvaltva 9600 / 115200 baudon ujra beallitja.
// UJ az 04-hez kepest:
//   * ONFRISSITES GITHUBROL: (08-tol: WiFi-csatlakozaskor) megnezi a GitHubon a verzio.txt-t;
//     ha ott nagyobb szam all, mint FW_VERZIO, letolti a traffipax.bin-t es frissul.
//     CSAK ALLO JARMUNEL (GPS < 3 km/h vagy nincs fix) es ha eppen nincs kamerajelzes.
//   * TOBB WIFI (max 3, pl. otthoni + telefon hotspot), a jelszavak az ESP sajat taraban (NVS),
//     NEM a programban -> a .bin nyugodtan lehet nyilvános GitHubon. Megadas egyszer, USB soros monitoron:
//        w1 <wifi neve>|<jelszo>     w2 ...     w3 ...      wl = lista (jelszo nelkul)
//   * Arduino IDE: Tools -> Partition Scheme: "Minimal SPIFFS (1.9MB APP with OTA)" (a HTTPS miatt nagyobb a program)
// IRANYSZURES CSAK AUTOPALYAN: ha a kamera autopalya / M-jelu gyorsforgalmi ut egyik
//   palyatesten all, tudjuk, melyik iranyt meri -> a SZEMBEN halado palyarol NEM jelez
//   (pl. M2 az M0-nal: csak Vac fele). Minden mas kameranal (fout, varos, korforgalom,
//   forgathato, vagy nincs uton az adat) MINDKET iranybol jelez.
//   Nincs gomb, nincs tanitas: inkabb szoljon feleslegesen, mint hogy kihagyjon egyet.
// Parja a Nanon: Nano_LED_traffipax_02 (az ESP csak "megmondja", a Nano villogtat).
//
// MUKODES
//   - Mikor kezd jelezni: IDOALAPU tavolsag = sebesseg x 20 s, de 250 es 900 m kozott
//       50 km/h -> 278 m | 90 km/h -> 500 m | 130 km/h -> 722 m
//   - ZOLD villogas:  a megengedett sebesseggel vagy alatta mesz
//   - PIROS villogas: a megengedett sebesseg FELETT mesz
//       -> ha lelassitasz a hatarra, atvalt zoldre (piros: hatar+1 km/h felett, zold: hatar vagy alatta)
//   - Minel kozelebb a kamera, annal GYORSABB a villogas (kb. 1,2 s-os ciklustol 0,15 s-ig)
//   - NARANCS (piros+zold) villogas: a kamerahoz nincs sebesseghatar az adatbazisban
//   - A kamera MELLETT ELHALADVA azonnal kikapcsol (es arra a kamerara nem jelez ujra,
//     amig 1 km-nel messzebb nem kerulsz tole)
//   - Ha lassitas miatt a "belepesi" tavolsag kisebb lesz, a mar jelzett kamera NEM tunik el:
//     elhaladasig (vagy 900 m-en tulig) jelez
//   - Nincs GPS-fix: 3 mp-enkent egy rovid narancs felvillanas (el a rendszer)
//
// BEKOTES (R4 SMD alaplap 12)
//   GPS:  TX -> GPIO5, RX <- GPIO6, 9600 baud
//   Nano: GPIO20 = RX (J3 2, Nano TX)  GPIO21 = TX (J3 3, Nano RX), 115200 baud
//   GPIO4 (Nano RST) bemenet marad - nem nyulunk hozza
//   LED:  a R4 lap piros/zold LED-je a NANON (D3 piros, D6 zold) - lasd "R4 LED bekotes 1"
//         + a SuperMini kek LED-je (GPIO8) es a GPIO3 is villog a jelzessel (szintol fuggetlenul)
//
// UZENET A NANONAK (200 ms-onkent):  "L <szin> <ciklus_ms>\n"
//   szin: 0 = ki, G = zold, R = piros, O = narancs, F = nincs fix (rovid narancs 3 mp-enkent)
//         o = folyamatos narancs (csak a frissites utani 3 hosszu villanashoz, Nano_LED_traffipax_02 kell)
//   A Nano 1 mp uzenet nelkul magatol kikapcsolja a LED-et.
//
// SOROS MONITOR (ESP USB, 115200, "Uj sor") parancsok:
//   ?                       = allapot
//   k                       = legkozelebbi 5 kamera (sorszammal)
//   t <kamera#> <kmh> [m]   = SZIMULALT MENET a kamera fele, pl. "t 123 130 1200"
//                             (a kamera elott [m] meterrol indul, alap 1200 m, a kamera iranyaban)
//   ts <kamera#> <kmh> [m]  = ugyanez a SZEMBEN halado iranybol (iranyos kameranal NEM szabad jeleznie)
//   s <kmh>                 = szimulacio kozben sebesseg-valtas (pl. lassitas: s 110)
//   x <lat> <lon> <kmh> <irany> = szimulalt menet tetszoleges pontbol/iranyba
//   n                       = szimulacio vege, vissza a GPS-re
//
// KAMERA-ADATOK: kamerak.h (OpenStreetMap highway=speed_camera, (c) OpenStreetMap kozremukodok, ODbL)
// WiFi: a mentett halozatok kozul a legerosebbhez csatlakozik; Arduino IDE-bol is frissitheto WiFi-n ("tempomat-esp").
// =============================================================================
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <HardwareSerial.h>
#include <math.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <esp_system.h>
#include "kamerak.h"
#include "sajatkam.h"                                 // 36: a telefonrol felvett traffipaxok

// ---------------- BEALLITASOK (itt finomithatod) ----------------
const float ELORE_S     = 20.0;   // ennyi masodperccel a kamera elott kezd jelezni
const float TAV_MIN_M   = 250.0;  // de legalabb ennyi meterrol
const float TAV_MAX_M   = 900.0;  // es legfeljebb ennyirol
const float TURES       = 0.0;    // km/h: ennyivel lehet a hatar folott meg ZOLD (negativ = szigorubb)
const int   CIKLUS_LASSU = 1200;  // ms: villogasi ciklus a jelzes elejen
const int   CIKLUS_GYORS = 150;   // ms: villogasi ciklus a kameranal
const float KOZEL_SZOG  = 60.0;   // fok: a haladasi irany ennyin belul mutasson a kamera fele
const float MIN_SEB     = 10.0;   // km/h: ez alatt nincs iranyfigyeles
const float CSEND_SEB   = 10.0;   // km/h: ennyinel VAGY ALATTA nincs jelzes (LED ki)
const float CSEND_VEGE  = 11.0;   // km/h: e folott jelez ujra (1 km/h hiszterezis a GPS-zaj ellen)
const float ELHALADT_M  = 25.0;
const float IRANY_TURES = 60.0;   // fok: ismert iranyu kameranal ennyin belul kell egyezni a haladasi iranyunkkal   // ha a legkisebb tavolsagnal ennyivel messzebb kerultunk -> elhaladtunk

const int PIN_GPS_RX = 5, PIN_GPS_TX = 6;
const int GPS_HZ = 5;                 // frissites masodpercenkent (1, 2, 5 vagy 10)
const int PIN_NANO_RX = 20, PIN_NANO_TX = 21;
const int PIN_NANO_RST = 4;
const int PIN_LED = 3;            // opcionalis kulso LED (aktiv HIGH)
const int PIN_LED_BE = 8;         // SuperMini kek LED (aktiv LOW)

HardwareSerial  GPS(1);
HardwareSerial& NANO = Serial0;

// ---------------- GPS allapot ----------------
bool   fix = false;
double lat = 0, lon = 0;
float  sebKmh = 0, irany = 0;
unsigned long utolsoFix = 0;
String sor;

// szimulacio (mozgo)
bool sim = false; unsigned long simVege = 0, simUtolso = 0;

// ---------------- jelzes allapota ----------------
extern bool egysKi;           // 34: telefon.h
extern int skElhKam; extern unsigned long skElhT; int skJelFazis(); char skJelSzin2();    // 36: sajatkam_muv.h
char  szin = 'F';            // '0','G','R','O','F'
int   ciklus = 0;
int   aktKamera = -1;        // amit eppen jelzunk
float aktTav = 0, aktMinTav = 1e9, aktBelepTav = 0;
int   elhagyott = -1;        // amelyik mellett most haladtunk el (1 km-ig nem jelez ra)
bool  pirosVolt = false;     // hiszterezishez
unsigned long nanoUtolso = 0; String nanoSor;

// ---------------- geometria ----------------
static inline double rad(double d) { return d * M_PI / 180.0; }
float tavolsag(double la1, double lo1, double la2, double lo2) {
  double x = rad(lo2 - lo1) * cos(rad((la1 + la2) / 2));
  double y = rad(la2 - la1);
  return (float)(sqrt(x * x + y * y) * 6371000.0);
}
float iranyszog(double la1, double lo1, double la2, double lo2) {
  double y = sin(rad(lo2 - lo1)) * cos(rad(la2));
  double x = cos(rad(la1)) * sin(rad(la2)) - sin(rad(la1)) * cos(rad(la2)) * cos(rad(lo2 - lo1));
  float b = (float)(atan2(y, x) * 180.0 / M_PI);
  return b < 0 ? b + 360 : b;
}
float szogKul(float a, float b) { float d = fabs(a - b); while (d > 360) d -= 360; return d > 180 ? 360 - d : d; }
float belepTav(float kmh) { float d = kmh / 3.6f * ELORE_S; return d < TAV_MIN_M ? TAV_MIN_M : (d > TAV_MAX_M ? TAV_MAX_M : d); }
double kLat(int i) { return kam(i).lat / 1e6; }
double kLon(int i) { return kam(i).lon / 1e6; }

// ---------------- NMEA ----------------
String mezo(const String& s, int n) {
  int start = 0;
  for (int i = 0; i < n; i++) { start = s.indexOf(',', start); if (start < 0) return ""; start++; }
  int end = s.indexOf(',', start); int e2 = s.indexOf('*', start);
  if (end < 0 || (e2 >= 0 && e2 < end)) end = e2;
  return end < 0 ? s.substring(start) : s.substring(start, end);
}
extern int gpsSat; extern bool telCam; int telDb();                                                                                         // 25: telefon.h
extern uint32_t gpsIdo; extern int gpsMag; uint32_t menetUtc(int ev, int ho, int nap, int o, int p, int mp);   // 24: menetnaplo.h
bool csekk(const String& s) {
  int st = s.indexOf('*'); if (s.length() < 6 || s[0] != '$' || st < 0 || st + 3 > (int)s.length()) return false;
  uint8_t x = 0; for (int i = 1; i < st; i++) x ^= (uint8_t)s[i];
  return strtol(s.substring(st + 1, st + 3).c_str(), nullptr, 16) == x;
}
double nmeaFok(const String& v, const String& ir, int fj) {
  if (v.length() < 5) return 0;
  double d = v.substring(0, fj).toDouble() + v.substring(fj).toDouble() / 60.0;
  return (ir == "S" || ir == "W") ? -d : d;
}
unsigned long gpsUtolsoJo = 0;      // utolso hibatlan NMEA-sor ideje (a baud-figyeleshez)
int rmcDb = 0, rmcHz = 0;          // RMC-sorok szama (a '?' kiirja, hany jon masodpercenkent)
void nmea(const String& s) {
  if (!csekk(s)) return;
  gpsUtolsoJo = millis();
  if (sim) return;
  if (mezo(s, 0).endsWith("GGA")) { gpsSat = mezo(s, 7).toInt(); if (mezo(s, 6).toInt() > 0) gpsMag = (int)lround(mezo(s, 9).toFloat()); return; }   // 24: magassag
  if (!mezo(s, 0).endsWith("RMC")) return;
  rmcDb++;
  if (mezo(s, 2) != "A") { fix = false; return; }
  lat = nmeaFok(mezo(s, 3), mezo(s, 4), 2);
  lon = nmeaFok(mezo(s, 5), mezo(s, 6), 3);
  sebKmh = mezo(s, 7).toFloat() * 1.852f;
  String c = mezo(s, 8); if (c.length()) irany = c.toFloat();
  String t = mezo(s, 1), n = mezo(s, 9);                 // 24: pontos ido (UTC)
  if (t.length() >= 6 && n.length() == 6)
    gpsIdo = menetUtc(2000 + n.substring(4, 6).toInt(), n.substring(2, 4).toInt(), n.substring(0, 2).toInt(),
                      t.substring(0, 2).toInt(), t.substring(2, 4).toInt(), t.substring(4, 6).toInt());
  fix = true; utolsoFix = millis();
}

// ---------------- GPS beallitas (ATGM336H, CASIC $PCAS) ----------------
void pcas(const char* torzs) {                    // pl. "PCAS02,200" -> "$PCAS02,200*xx\r\n"
  uint8_t x = 0; for (const char* c = torzs; *c; c++) x ^= (uint8_t)*c;
  char buf[64]; snprintf(buf, sizeof buf, "$%s*%02X\r\n", torzs, x);
  GPS.print(buf); GPS.flush();
}
int gpsBaud = 0; unsigned long tGpsBeall = 0; int gpsProba = 0;
void gpsBeallit() {
  // 1) a regi (9600) sebessegen is es az uj (115200) sebessegen is elkuldjuk a baud-valtast
  GPS.updateBaudRate(9600);   delay(20); pcas("PCAS01,5"); delay(80);
  GPS.updateBaudRate(115200); delay(20); pcas("PCAS01,5"); delay(80);
  // 2) 115200-on: frissitesi ido + csak RMC es GGA
  char b[24]; snprintf(b, sizeof b, "PCAS02,%d", 1000 / GPS_HZ); pcas(b); delay(50);
  pcas("PCAS03,1,0,0,0,1,0,0,0,0,0,,,0,0"); delay(50);
  gpsBaud = 115200; tGpsBeall = millis(); gpsProba++;
  Serial.printf("GPS: beallitas %d. probalkozas (115200 baud, %d Hz)\n", gpsProba, GPS_HZ);
}
void gpsFigyel() {                                 // ha 4 mp-ig nem jon jo sor, ujra beallitjuk
  if (millis() - tGpsBeall < 4000) return;
  if (millis() - gpsUtolsoJo < 4000) return;
  gpsBeallit();
}

// ---------------- a lenyeg ----------------
bool iranyunkbaMer(int i) {                         // ismert iranyu kamera: a mi iranyunkat meri-e?
  int ki = kam(i).irany;
  if (ki < 0 || sebKmh < MIN_SEB) return true;      // ismeretlen irany / allunk -> jelez
  return szogKul(irany, (float)ki) <= IRANY_TURES;
}
bool elottunk(int i, float d, bool szigoru = false) {   // a kamera elottunk van-e (iranyban)
  if (sebKmh < MIN_SEB) return true;
  if (d < 30 && !szigoru) return true;              // a mar jelzett kamera kozvetlen kozeleben a GPS-irany zajos
  return szogKul(iranyszog(lat, lon, kLat(i), kLon(i)), irany) <= KOZEL_SZOG;
}
bool csend = false;            // 10 km/h vagy alatta: nincs jelzes
void ertekel() {
  if (egysKi) { szin = '0'; ciklus = 0; aktKamera = -1; return; }          // 34: kikapcsolt egyseg
  if (!telCam) { szin = '0'; ciklus = 0; aktKamera = -1; return; }          // 25: a telefonrol kikapcsolva
  if (!fix || millis() - utolsoFix > 3000) { szin = 'F'; ciklus = 0; aktKamera = -1; return; }

  // 0) lassu haladas (<= 10 km/h): nincs jelzes. A mar jelzett kamerat megtartjuk,
  //    gyorsulas utan (11 km/h felett) ott folytatja, ahol abbahagyta.
  if (csend) csend = sebKmh <= CSEND_VEGE;
  else       csend = sebKmh <= CSEND_SEB;
  if (csend) { szin = '0'; ciklus = 0; return; }

  // 1) a mar jelzett kamera: elhaladtunk mellette?
  if (aktKamera >= 0) {
    float d = tavolsag(lat, lon, kLat(aktKamera), kLon(aktKamera));
    if (d < aktMinTav) aktMinTav = d;
    bool elhaladt = (d > aktMinTav + ELHALADT_M) || !elottunk(aktKamera, d) || d > TAV_MAX_M;
    if (elhaladt) {
      Serial.printf(">> kamera #%d elhagyva (legkozelebb %.0f m) -> LED KI\n", aktKamera, aktMinTav);
      if (aktMinTav <= 60) { skElhKam = aktKamera; skElhT = millis(); }       // 36: valoban mellette mentunk el
      elhagyott = aktKamera; aktKamera = -1;
    } else aktTav = d;
  }
  // elhagyott kamera "felejtese" 1 km utan
  if (elhagyott >= 0 && tavolsag(lat, lon, kLat(elhagyott), kLon(elhagyott)) > 1000) elhagyott = -1;

  // 2) uj kamera keresese (ha nincs aktiv), idoalapu belepesi tavolsaggal
  if (aktKamera < 0) {
    float hatarTav = belepTav(sebKmh);
    int best = -1; float bestTav = 1e9;
    for (int i = 0; i < kamDb(); i++) {
      if (i == elhagyott) continue;
      double kla = kLat(i), klo = kLon(i);
      if (fabs(kla - lat) > 0.0095 || fabs(klo - lon) > 0.014) continue;   // ~1 km elozetes szures
      float d = tavolsag(lat, lon, kla, klo);
      if (d < 40 || d > hatarTav + kamSugar(i) || !elottunk(i, d, true)) continue;   // uj kamera: legalabb 40 m-re elottunk
      if (!iranyunkbaMer(i)) continue;                                  // szemkozti palya kameraja
      if (kamKi(i)) continue;                                           // 36: kikapcsolt hely
      if (d < bestTav) { bestTav = d; best = i; }
    }
    if (best >= 0) {
      aktKamera = best; aktTav = aktMinTav = bestTav; aktBelepTav = hatarTav; pirosVolt = false;
      Serial.printf(">> JELZES: kamera #%d %.0f m-re (belepes %.0f m, %.0f km/h)\n", best, bestTav, hatarTav, sebKmh);
    }
  }
  if (aktKamera < 0) { szin = '0'; ciklus = 0; return; }

  // 3) szin (1 km/h hiszterezissel) es villogasi sebesseg (kozelebb = gyorsabb)
  int hatar = kam(aktKamera).maxspeed;
  if (hatar == 0) szin = 'O';
  else {
    float h = hatar + TURES;
    if (pirosVolt) pirosVolt = sebKmh > h;            // pirosbol zold: ha a hatarra (vagy ala) lassitottal
    else pirosVolt = sebKmh > h + 1.0f;               // zoldbol piros: 1 km/h-val a hatar felett (GPS-zaj ellen)
    szin = pirosVolt ? 'R' : 'G';
  }
  float ar = aktTav / (aktBelepTav > 1 ? aktBelepTav : TAV_MAX_M);
  if (ar > 1) ar = 1;
  if (ar < 0) ar = 0;
  ciklus = CIKLUS_GYORS + (int)((CIKLUS_LASSU - CIKLUS_GYORS) * ar);
}

// ---------------- kijelzes: Nano + sajat LED-ek ----------------
void nanoKuld() {
  int j = skJelFazis();                                  // 36: felvetel / kikapcsolas visszajelzese
  if (j) NANO.printf("L %c 0\n", j == 1 ? skJelSzin2() : '0'); else NANO.printf("L %c %d\n", szin, ciklus);
}
void sajatLed() {
  unsigned long m = millis(); bool be;
  if (szin == '0') be = false;
  else if (szin == 'F') be = (m % 3000) < 40;
  else be = (m % ciklus) < (unsigned long)(ciklus / 2);
  digitalWrite(PIN_LED, be ? HIGH : LOW); digitalWrite(PIN_LED_BE, be ? LOW : HIGH);
}

// ---------------- szimulacio ----------------
void simLepes() {
  if (!sim) return;
  unsigned long m = millis(); float dt = (m - simUtolso) / 1000.0f; simUtolso = m;
  double ut = sebKmh / 3.6 * dt;                                   // meter
  lat += ut * cos(rad(irany)) / 111195.0;
  lon += ut * sin(rad(irany)) / (111195.0 * cos(rad(lat)));
  fix = true; utolsoFix = m;
  if (m > simVege) { sim = false; fix = false; Serial.println("Szimulacio lejart."); }
}
void simIndit(double a, double b, float v, float c) {
  sim = true; simVege = millis() + 180000; simUtolso = millis();
  lat = a; lon = b; sebKmh = v; irany = c; fix = true; utolsoFix = millis();
  aktKamera = -1; elhagyott = -1;
}

// ---------------- WiFi / OTA / GitHub-frissites ----------------
const int   FW_VERZIO = 38;      // <-- minden uj kiadasnal NOVELD, es ugyanezt ird a GitHub verzio.txt-be
const int   FW_ALVER  = 1;       // <-- 29.1: alverzio (0-99); 29 es 1 -> a verzio.txt-be "29.1"
const int   FW_SZAM   = FW_VERZIO * 100 + FW_ALVER;      // ezt hasonlitjuk: 29 -> 2900, 29.1 -> 2901, 30 -> 3000
// "30" -> 3000, "30.1" -> 3001; barmi mas (ures, betu, tul nagy alverzio): -1
int verSzam(String s) {
  s.trim(); int p = s.indexOf('.'); String a = p < 0 ? s : s.substring(0, p), b = p < 0 ? String("0") : s.substring(p + 1);
  if (!a.length() || a.length() > 5 || !b.length() || b.length() > 2) return -1;
  for (size_t i = 0; i < a.length(); i++) if (!isdigit((unsigned char)a[i])) return -1;
  for (size_t i = 0; i < b.length(); i++) if (!isdigit((unsigned char)b[i])) return -1;
  return a.toInt() * 100 + b.toInt();
}
String verNev(int n) { return n % 100 ? String(n / 100) + "." + String(n % 100) : String(n / 100); }
const char* GH_VERZIO = "https://raw.githubusercontent.com/Pi33r/tempomat-esp/main/traffipax/verzio.txt";
const char* GH_BIN    = "https://raw.githubusercontent.com/Pi33r/tempomat-esp/main/traffipax/traffipax.bin";
const unsigned long FRISS_SZUNET[3] = { 5000, 10000, 20000 };   // 20: sikertelen GitHub-proba utan ennyi szunet
const int   GH_TIMEOUT = 15000;                         // 20: HTTP-idotullepes (hotspoton a 8 mp kevés volt)
const int   LETOLT_CIKLUS = 150;                        // ms: suru narancs villogas letoltes kozben

Preferences pref;
// 30: mit csinal eppen a loop() (az oldal kiirja): 0 semmi, 1 frissitest keres, 2 letolt, 3 utat kuld, 4 Nano-csomagot keres
volatile uint8_t telMunka = 0;
struct MunkaJel { uint8_t e; MunkaJel(uint8_t k) { e = telMunka; telMunka = k; } ~MunkaJel() { telMunka = e; } };
extern bool telMozgF; extern bool telKezi, telKuldMost; bool telFoglal();                       // telefon.h
uint32_t loopMax = 0; const char* loopOk = "-"; const char* loopMost = ""; // a leghosszabb loop()-kor es a lepese
String wNev[3], wJel[3];
bool wifiVolt = false, otaFut = false;
bool frissKell = false;          // WiFi-csatlakozaskor lesz true -> egyszer megnezi a GitHubot
unsigned long tWifiProba = 0, tFriss = 0;
// 12: a WiFi csak indulas utan el (frissitesre), utana kikapcsol
const unsigned long WIFI_KERES_MS = 5UL * 60UL * 1000UL;   // ennyi ideig keres ismert halozatot
const unsigned long WIFI_KEZI_MS  = 10UL * 60UL * 1000UL;  // "wifi" parancs: ennyi ideig marad bekapcsolva
const int   FRISS_MAX_PROBA = 4;                            // 20: ennyi proba osszesen (1 + 3 ujra), utana feladja
bool wifiAktiv = false;
unsigned long tWifiBe = 0, wifiKeziIg = 0;                  // wifiKeziIg: eddig nem kapcsol ki magatol (0 = nincs)
int frissProba = 0;
int nanoGhProba = 0; bool espGhKesz = false;                // 20: a Nano-resz probai; az ESP-resz mar kesz
bool githubKesz = false;                                    // ebben a WiFi-ciklusban mar megnezte a GitHubot

// ---- LED-jelzes a frissiteshez ----
// letoltes kozben: a httpUpdate hivja (minden beerkezett adagnal) -> suru narancs, max 200 ms-onkent uzen a Nanonak
unsigned long tLetoltLed = 0;
void letoltesLed(int kesz, int ossz) {
  unsigned long m = millis(); if (telMunka == 1) telMunka = 2;             // 30
  bool be = (m % LETOLT_CIKLUS) < (LETOLT_CIKLUS / 2);
  digitalWrite(PIN_LED, be ? HIGH : LOW); digitalWrite(PIN_LED_BE, be ? LOW : HIGH);
  if (m - tLetoltLed >= 200) {
    tLetoltLed = m;
    NANO.printf("L O %d\n", LETOLT_CIKLUS);
    if (ossz > 0) Serial.printf("  letoltes: %d%%\n", (int)(100LL * kesz / ossz));
  }
}
// 3 hosszu villanas: c = 'o' narancs (ESP-frissites sikerult), 'g' zold (Nano-frissites sikerult), 'r' piros (sikertelen).
// Kb. 3,6 s, blokkol - csak allo jarmunel / a setup()-ban.
// 20: egy hosszu (1,5 mp) jelzes, pl. 'o' = "a GitHub vegleg nem erheto el"
void egyHosszu(char c) {
  char be[8]; snprintf(be, sizeof be, "L %c 0", c);
  for (int t = 0; t < 15; t++) { NANO.println(be); digitalWrite(PIN_LED, HIGH); digitalWrite(PIN_LED_BE, LOW); delay(100); }
  NANO.println("L 0 0"); digitalWrite(PIN_LED, LOW); digitalWrite(PIN_LED_BE, HIGH);
}
void haromHosszu(char c) {
  char be[8]; snprintf(be, sizeof be, "L %c 0", c);
  for (int k = 0; k < 3; k++) {
    for (int t = 0; t < 8; t++) { NANO.println(be); digitalWrite(PIN_LED, HIGH); digitalWrite(PIN_LED_BE, LOW);  delay(100); }  // 800 ms BE
    for (int t = 0; t < 4; t++) { NANO.println("L 0 0"); digitalWrite(PIN_LED, LOW);  digitalWrite(PIN_LED_BE, HIGH); delay(100); }  // 400 ms KI
  }
}

// ---- ujraindulas oka (diagnosztika, NVS "diag") ----
esp_reset_reason_t ujrOk = ESP_RST_UNKNOWN;
const char* okNev(int r) {
  switch (r) {
    case ESP_RST_POWERON: return "bekapcsolas (tap ra)";
    case ESP_RST_SW: return "szoftveres ujrainditas (pl. frissites utan)";
    case ESP_RST_PANIC: return "OSSZEOMLAS (panic)";
    case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "WATCHDOG (lefagyas)";
    case ESP_RST_BROWNOUT: return "FESZULTSEGESES (brownout) - tap gyenge";
    case ESP_RST_DEEPSLEEP: return "melyalvasbol ebredes";
    case ESP_RST_EXT: return "kulso reset";
    case ESP_RST_USB: return "USB reset";
    default: return "ismeretlen";
  }
}
void diagIndulas() {
  ujrOk = esp_reset_reason();
  pref.begin("diag", false);
  pref.putInt("utolso", (int)ujrOk);
  const char* kulcs = nullptr;
  if (ujrOk == ESP_RST_BROWNOUT) kulcs = "bo";
  else if (ujrOk == ESP_RST_PANIC) kulcs = "pa";
  else if (ujrOk == ESP_RST_INT_WDT || ujrOk == ESP_RST_TASK_WDT || ujrOk == ESP_RST_WDT) kulcs = "wd";
  if (kulcs) pref.putInt(kulcs, pref.getInt(kulcs, 0) + 1);
  pref.putInt("ind", pref.getInt("ind", 0) + 1);
  pref.end();
  Serial.printf("\nUJRAINDULAS OKA: %s\n", okNev(ujrOk));
}
void diagKiir() {
  pref.begin("diag", true);
  Serial.printf("Verzio: %s | most: %s | indulasok: %d, ebbol feszultsegeses: %d, osszeomlas: %d, watchdog: %d\n",
                verNev(FW_SZAM).c_str(), okNev(ujrOk), pref.getInt("ind", 0), pref.getInt("bo", 0), pref.getInt("pa", 0), pref.getInt("wd", 0));
  pref.end();
}

void wifiBetolt() {
  pref.begin("wifi", true);
  for (int i = 0; i < 3; i++) { wNev[i] = pref.getString(("n" + String(i)).c_str(), ""); wJel[i] = pref.getString(("p" + String(i)).c_str(), ""); }
  pref.end();
}
void wifiMent(int i, const String& n, const String& p) {
  pref.begin("wifi", false);
  pref.putString(("n" + String(i)).c_str(), n); pref.putString(("p" + String(i)).c_str(), p);
  pref.end(); wNev[i] = n; wJel[i] = p;
}
void wifiLista() {
  for (int i = 0; i < 3; i++) Serial.printf("  w%d: %s\n", i + 1, wNev[i].length() ? wNev[i].c_str() : "(ures)");
  Serial.printf("  most: %s\n", WiFi.status() == WL_CONNECTED ? (WiFi.SSID() + "  RSSI " + String(WiFi.RSSI())).c_str() : "nincs kapcsolat");
}
// nem blokkolo: hatterben keres, a legerosebb ismert adohoz csatlakozik
void wifiKezel() {
  if (WiFi.status() == WL_CONNECTED) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  if (n >= 0 && telFoglal()) { WiFi.scanDelete(); return; }                  // 30
  if (n >= 0) {
    int best = -1, bestR = -1000, bestK = -1;
    for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++)
      if (wNev[k].length() && WiFi.SSID(i) == wNev[k] && WiFi.RSSI(i) > bestR) { best = i; bestR = WiFi.RSSI(i); bestK = k; }
    if (best >= 0) {
      Serial.printf("WiFi: csatlakozas: %s (RSSI %d)\n", wNev[bestK].c_str(), bestR);
      WiFi.setTxPower(WIFI_POWER_8_5dBm);               // 10: mar a csatlakozas ELOTT alacsony adas
      WiFi.begin(wNev[bestK].c_str(), wJel[bestK].c_str(), WiFi.channel(best), WiFi.BSSID(best));
      WiFi.setTxPower(WIFI_POWER_8_5dBm);               // SuperMini: 8,5 dBm a stabil
    }
    WiFi.scanDelete();
    tWifiProba = millis();
    return;
  }
  if (telFoglal()) return;                               // 30: telefon van rajtunk -> nem keresunk internetes halozatot
  static unsigned long tKor = 0;                         // 25: amig telefon van rajtunk, ciklusonkent csak egyszer keres (a kereses zavarja)
  if (telDb() && tKor == tWifiBe && !wifiKeziIg) return;
  if (millis() - tWifiProba > (telKezi ? 12000UL : 20000UL)) {   // 33: kezzel inditva surubben                  // 20 mp-enkent uj kereses, ha nincs kapcsolat
    bool van = false; for (int k = 0; k < 3; k++) if (wNev[k].length()) van = true;
    tWifiProba = millis();
    if (van) { tKor = tWifiBe; WiFi.setTxPower(WIFI_POWER_8_5dBm); WiFi.scanNetworks(true); }
  }
}
#include "nano_frissito.h"                            // 13: a Nano frissitese
#include "kulsomem.h"                                 // 37: kulso memoriachip
#include "menetnaplo.h"                               // 24: utvonal rogzitese
#include "osszesito.h"                                // 30: osszesito, traffipax-naplo
#include "kameralista.h"                              // 34: traffipaxlista a GitHubrol
#include "sajatkam_muv.h"                             // 36: traffipax felvetele / kikapcsolasa
#include "telefon.h"                                  // 25: telefonos oldal
void wifiBe(unsigned long keziMs) {
  if (!wifiAktiv) {
    WiFi.mode(apFut ? WIFI_AP_STA : WIFI_STA);           // 25: a sajat halozat maradjon
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    WiFi.setHostname("tempomat-esp");
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    ArduinoOTA.begin();
    wifiAktiv = true; wifiVolt = false; githubKesz = false; frissProba = 0; frissKell = false; tFriss = 0; nanoFrissKesz = kamListaKesz = false; kamGhProba = 0;
    nanoGhProba = 0; espGhKesz = false;
    tWifiProba = millis() - 20000 + 3000;                // 3 mp mulva keres
  }
  tWifiBe = millis();
  wifiKeziIg = keziMs ? millis() + keziMs : 0;
  Serial.printf("WiFi: BEKAPCSOLVA (%s)\n", keziMs ? "kezi, 10 percre" : "frissites-ellenorzes, max. 5 perc kereses");
}
void wifiKi(const char* ok) {
  if (!wifiAktiv) return;
  ArduinoOTA.end();
  WiFi.scanDelete();
  WiFi.disconnect(!apFut);
  WiFi.mode(apFut ? WIFI_AP : WIFI_OFF);                 // 25
  wifiAktiv = false; wifiVolt = false; frissKell = false; wifiKeziIg = 0;
  if (telKuldAll == 1) telKuldAll = 3;                   // 30: a kezi kuldes nem sikerult
  telKezi = telKuldMost = false;
  Serial.printf("WiFi: KIKAPCSOLVA (%s)\n", ok);
}
// mikor kapcsoljon ki magatol
void wifiIdozito() {
  if (!wifiAktiv || otaFut) return;
  if (wifiKeziIg) { if ((long)(millis() - wifiKeziIg) >= 0) wifiKi("lejart a 10 perc"); return; }
  if (githubKesz) { wifiKi("a frissites-ellenorzes kesz"); return; }
  if (frissProba >= FRISS_MAX_PROBA) { wifiKi("a GitHub nem erheto el"); return; }
  if (telFoglal()) { tWifiBe = millis(); if (WiFi.status() != WL_CONNECTED) WiFi.setAutoReconnect(false); return; }   // 30: a telefon utan az 5 perces kereses ujra indul
  if (WiFi.status() != WL_CONNECTED && millis() - tWifiBe >= WIFI_KERES_MS) wifiKi("5 perc alatt nem volt ismert WiFi / megszakadt");
  // ha csatlakozva van, de meg nem nezhette meg a GitHubot (pl. menet kozben), bekapcsolva marad
}
void wifiIndit() {
  wifiBetolt();
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);                   // 10: rogton az inditaskor alacsony adoteljesitmeny
  WiFi.setHostname("tempomat-esp");
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  ArduinoOTA.setHostname("tempomat-esp");
  ArduinoOTA.onStart([] { otaFut = true; Serial.println("[OTA] uj program erkezik..."); szin = '0'; NANO.println("L 0 0"); });
  ArduinoOTA.onError([](ota_error_t e) { otaFut = false; });
  ArduinoOTA.begin();
  wifiAktiv = true; tWifiBe = millis(); wifiVolt = false; githubKesz = false; frissProba = 0; frissKell = false; tFriss = 0; wifiKeziIg = 0; nanoFrissKesz = kamListaKesz = false; kamGhProba = 0; nanoGhProba = 0; espGhKesz = false;
  bool van = false; for (int k = 0; k < 3; k++) if (wNev[k].length()) van = true;
  if (!van) { wifiKi("nincs mentett WiFi"); return; }
  tWifiProba = millis() - 20000 + (ujrOk == ESP_RST_BROWNOUT ? 10000 : 3000);   // 3 mp (feszultseges utan 10 mp) mulva keres
  Serial.println("WiFi: keres (max. 5 percig), a frissites-ellenorzes utan kikapcsol.");
}

// GitHub: van-e ujabb verzio? (csak allo jarmunel hivjuk)
// Visszateres: true = a verzio.txt lejott (akar volt uj, akar nem), false = nem sikerult elerni.
// Ha a GitHubon nem nagyobb a szam, NEM tolt le semmit (csak a par bajtos verzio.txt-t nezte meg).
bool githubFrissites(bool kenyszer) {
  if (!wifiAktiv) { if (kenyszer) Serial.println("GitHub: a WiFi ki van kapcsolva ('wifi' paranccsal bekapcsolhato)."); return false; }
  if (WiFi.status() != WL_CONNECTED) { if (kenyszer) Serial.println("GitHub: nincs WiFi."); return false; }
  MunkaJel mj(1);                                      // 30
  WiFiClientSecure kl; kl.setInsecure();               // lasd: megjegyzes a leirasban
  HTTPClient h; int uj = -1;
  h.setTimeout(GH_TIMEOUT);
  if (h.begin(kl, GH_VERZIO)) {
    int kod = h.GET();
    if (kod == 200) uj = verSzam(h.getString());         // 29.1: alverzio is
    else Serial.printf("GitHub: verzio.txt hiba %d\n", kod);
    h.end();
  }
  if (uj < 0) { Serial.println("GitHub: a verzio.txt nem erheto el."); return false; }
  ghVer = uj;                                          // 25
  Serial.printf("GitHub: sajat verzio %s, GitHubon %s\n", verNev(FW_SZAM).c_str(), verNev(uj).c_str());
  if (uj <= FW_SZAM) { Serial.println("GitHub: nincs ujabb verzio, nincs letoltes."); return true; }

  Serial.println("GitHub: UJ VERZIO -> letoltes es frissites (kb. 30-60 mp, ne aramtalanitsd!)");
  aktKamera = -1; szin = '0';
  NANO.printf("L O %d\n", LETOLT_CIKLUS);              // mar a kapcsolodaskor villogjon
  HTTPUpdate hu(GH_TIMEOUT);                           // 20: hosszabb idotullepes
  hu.rebootOnUpdate(false);                            // magunk inditjuk ujra, elotte megjegyezzuk a sikert
  hu.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  hu.onProgress(letoltesLed);
  WiFiClientSecure kl2; kl2.setInsecure();
  t_httpUpdate_return r = hu.update(kl2, GH_BIN);
  if (r == HTTP_UPDATE_OK) {
    pref.begin("friss", false); pref.putInt("uj", uj); pref.end();   // ujraindulas utan: 3 hosszu narancs
    Serial.println("GitHub: frissites KESZ -> ujraindulas");
    osszMent("frissites");                             // 30
    NANO.println("L 0 0"); delay(300);
    ESP.restart();
  }
  NANO.println("L 0 0");
  digitalWrite(PIN_LED, LOW); digitalWrite(PIN_LED_BE, HIGH);
  if (r == HTTP_UPDATE_FAILED) {                       // 20: ujraprobalhato (a regi program ep, az OTA-terulet ujrairhato)
    bool utolso = frissProba + 1 >= FRISS_MAX_PROBA;
    Serial.printf("GitHub: frissites HIBA (%d): %s -> a regi program fut tovabb%s\n", hu.getLastError(), hu.getLastErrorString().c_str(),
                  utolso ? "; 3 hosszu PIROS" : "; ujraprobalom");
    if (utolso) haromHosszu('r');                      // 15
    return false;
  }
  return true;
}
// Csak akkor nez a GitHubra, ha (1) most csatlakozott WiFi-re, (2) allunk, (3) nincs kamerajelzes.
// Ha mozgas kozben csatlakozott (pl. telefonos hotspot), megvarja, amig megallsz.
bool menetVar = false;                                 // 24: a kuldes a Nano-frissites vegere var
void menetUjraWifi() {
  static bool volt = false;                             // indulasonkent legfeljebb egyszer
  if (!menetVar || volt || wifiAktiv || fuggoVer || figyFazis || (fix && sebKmh >= 3.0f)) return;
  volt = true; menetVar = false;
  Serial.println("Menet: a Nano-frissites kesz -> WiFi ujra, az utvonal kuldesehez."); wifiBe(0);
}
void frissitesKezel() {
  if (!frissKell || WiFi.status() != WL_CONNECTED) return;
  bool all = !fix || sebKmh < 3.0f;
  if ((!all && !telMozgF) || aktKamera >= 0 || telFoglal()) return;     // 32: kapcsoloval mozgas kozben is; 30: amig telefon van rajtunk, semmi uj internetes munka nem indul
  menetMent("frissites elott");                          // 24: ujraindulas elott a RAM-ban levo pontok is
  // 20: sikertelen proba utan 5 / 10 / 20 mp szunet, osszesen FRISS_MAX_PROBA proba (kulon az ESP- es a Nano-resznek)
  int hiba = !espGhKesz ? frissProba : !kamListaKesz ? kamGhProba : nanoGhProba;
  if (hiba && millis() - tFriss < FRISS_SZUNET[min(hiba, 3) - 1]) return;
  tFriss = millis();
  if (!espGhKesz) {
    if (githubFrissites(false)) { espGhKesz = true; }                 // sikerult ranezni (az ESP nem frissult)
    else {
      frissProba++;
      if (frissProba >= FRISS_MAX_PROBA) {
        Serial.printf("GitHub: VEGLEG NEM ERHETO EL (%d proba) -> 1 hosszu NARANCS, WiFi KI; a kovetkezo inditaskor ujra.\n", frissProba);
        egyHosszu('o');                                              // a wifiIdozito kapcsolja ki a WiFi-t
      } else Serial.printf("GitHub: %d. proba sikertelen -> %lu mp mulva ujra.\n", frissProba, FRISS_SZUNET[frissProba - 1] / 1000);
      return;
    }
  }
  if (telFoglal()) return;                                           // 30: kozben fellepett egy telefon: a tobbi kesobb
  if (!kamListaKesz) {                                               // 34: traffipaxlista. Ha nem sikerul, a regi lista el, es megyunk tovabb
    bool kj; { MunkaJel mj(5); kj = kameraFrissites(); }
    if (!kj && ++kamGhProba < FRISS_MAX_PROBA) { Serial.printf("Kameralista: %d. proba sikertelen -> %lu mp mulva ujra.\n", kamGhProba, FRISS_SZUNET[kamGhProba - 1] / 1000); return; }
    kamListaKesz = true;
    if (telFoglal()) return;
  }
  if (!nanoFrissKesz) {                                              // 13: utana a Nano (ha van parositva)
    bool nj; { MunkaJel mj(4); nj = nanoFrissites(false); }
    if (!nj) {
      nanoGhProba++;
      if (nanoGhProba < FRISS_MAX_PROBA) { Serial.printf("Nano-GitHub: %d. proba sikertelen -> %lu mp mulva ujra.\n", nanoGhProba, FRISS_SZUNET[nanoGhProba - 1] / 1000); return; }
      Serial.printf("Nano-GitHub: VEGLEG NEM ERHETO EL (%d proba) -> 1 hosszu NARANCS, WiFi KI; a kovetkezo inditaskor ujra.\n", nanoGhProba);
      egyHosszu('o');
    }
    nanoFrissKesz = true;
  }
  // 24: utvonal kuldese, csak a frissitesek utan. Ha a Nano-csomag meg atkuldesre var, 30 mp-ig megvarjuk;
  //     ha kozben elindul (a WiFi-t kikapcsolja), a menetUjraWifi() a vegen visszakapcsolja a WiFi-t.
  if (telFoglal()) return;                                           // 30
  if (menetGsId.length() && ((telAuto && all && !egysKi) || telKuldMost)) {      // 32: menet kozben magatol nem kuld; 25: az oldalon kikapcsolhato
    static unsigned long tVar = 0;
    if (fuggoVer) { menetVar = true; if (!tVar) tVar = millis(); if (millis() - tVar < 30000) return; }
    tVar = 0; menetVar = false;
    bool kj; { MunkaJel mj(3); kj = menetKuld(false); }
    if (telKuldMost) { telKuldAll = kj ? 2 : 3; telKuldMost = false; }   // 30
  }
  frissKell = false;
  githubKesz = true;                                                 // kesz, a WiFi mehet ki
}

// ---------------- kiiras / parancsok ----------------
const char* szinNev() {
  switch (szin) { case 'G': return "ZOLD"; case 'R': return "PIROS"; case 'O': return "NARANCS (nincs hatar)"; case 'F': return "nincs GPS-fix"; default: return csend ? "LED ki (10 km/h vagy lassabb)" : "LED ki"; }
}
void allapot() {
  Serial.printf("%s %.5f %.5f %.0f km/h ir %.0f | belepes %.0f m | ", sim ? "[SZIM]" : (fix ? "GPS" : "nincs fix"),
                lat, lon, sebKmh, irany, belepTav(sebKmh));
  if (aktKamera >= 0) {
    int h = kam(aktKamera).maxspeed;
    Serial.printf("kamera #%d %.0f m, hatar %s -> %s, ciklus %d ms", aktKamera, aktTav,
                  h ? (String(h) + " km/h").c_str() : "?", szinNev(), ciklus);
  } else Serial.printf("-> %s", szinNev());
  Serial.printf(" | GPS %d Hz", rmcHz);
  Serial.printf(" | WiFi: %s", !wifiAktiv ? "KI" : (WiFi.status() == WL_CONNECTED ? "CSATL." : "KERES"));
  Serial.printf(" | Nano: %s\n", (nanoUtolso && millis() - nanoUtolso < 5000) ? "OK" : "NINCS VALASZ");
}
void legkozelebbiek() {
  if (!fix) { Serial.println("Nincs pozicio (GPS-fix vagy x/t parancs kell)."); return; }
  int idx[5]; float tv[5]; for (int k = 0; k < 5; k++) { idx[k] = -1; tv[k] = 1e12; }
  for (int i = 0; i < kamDb(); i++) {
    float d = tavolsag(lat, lon, kLat(i), kLon(i));
    for (int k = 0; k < 5; k++) if (d < tv[k]) { for (int j = 4; j > k; j--) { tv[j] = tv[j-1]; idx[j] = idx[j-1]; } tv[k] = d; idx[k] = i; break; }
  }
  for (int k = 0; k < 5 && idx[k] >= 0; k++)
    Serial.printf("  #%d  %.5f %.5f  %.1f km  hatar %d  irany %s\n", idx[k], kLat(idx[k]), kLon(idx[k]), tv[k] / 1000, kam(idx[k]).maxspeed,
                  kam(idx[k]).irany >= 0 ? (String(kam(idx[k]).irany) + " fok").c_str() : "mindket");
}
void parancs(String p) {
  bool mozog = nanoMozog();                         // 16: a Nano jelentett sebessege alapjan (GPS nelkul)
  if (p.indexOf("\x1bTBOOT!") >= 0) { if (!mozog) nanoAtjaro(true); return; }   // 14: a laptopos eszkoz jelszava -> atjaro
  p.trim();
  if (p == "?") allapot();
  else if (p == "ap" || p.startsWith("ap ")) telSoros(p);           // 25
  else if (p == "m") menetAllapot();                               // 24
  else if (p.startsWith("gs ")) { String q = p.substring(3); q.trim(); menetGsBeallit(q); }
  else if (p == "mk") { if (mozog || (fix && sebKmh >= 3.0f) || otaFut || figyFazis || fuggoVer) Serial.println("Menet: csak allo jarmunel, frissitesen kivul."); else menetKuld(true); }
  else if (p == "mg") { if (mozog || (fix && sebKmh >= 3.0f) || otaFut || figyFazis) Serial.println("Menet: csak allo jarmunel, frissitesen kivul."); else menetGpx(); }
  else if (p == "k") legkozelebbiek();
  else if (p == "km") { if (mozog || (fix && sebKmh >= 3.0f) || otaFut || figyFazis) Serial.println("Csak allo jarmunel, frissitesen kivul."); else telVegrehajt("km"); }   // 37
  else if (p == "kl") klKiir();                                    // 34
  else if (p == "kl torol") { const esp_partition_t* q = klHol(); klBeepitett(); if (q) esp_partition_erase_range(q, 0xF000, 4096); klKiir(); }
  else if (p == "n") { sim = false; fix = false; Serial.println("Szimulacio vege."); }
  else if (p.length() > 3 && p[0] == 'w' && p[1] >= '1' && p[1] <= '3' && p[2] == ' ') {
    int k = p[1] - '1'; String r = p.substring(3); int b = r.indexOf('|');
    if (b < 1) Serial.println("Hasznalat: w1 <wifi neve>|<jelszo>");
    else { wifiMent(k, r.substring(0, b), r.substring(b + 1)); Serial.printf("Mentve w%d: %s\n", k + 1, wNev[k].c_str());
           if (!wifiAktiv) wifiBe(0); else { WiFi.disconnect(); tWifiProba = millis() - 20000; tWifiBe = millis(); } }
  }
  else if (p == "wl") wifiLista();
  else if (p == "wifi") wifiBe(WIFI_KEZI_MS);
  else if ((p == "nanoid" || p == "atjaro" || p == "nanodfu") && mozog) Serial.println("Nano: a Nano mozgast jelent -> NEM (reset = a tempomat leall).");
  else if (p == "nanoid") nanoParosit();
  else if (p == "atjaro") nanoAtjaro();
  else if (p == "nanodfu") { if (otaFut || figyFazis) Serial.println("Nano: most NEM (frissites / figyeles folyamatban)."); else nanoDfu(); }   // 22
  else if (p == "nanok") nanoFuggoKezel(true);                     // 15: fuggo csomag atkuldese most (kezi felulbiralas)
  else if (p == "nanov") { if (figyFazis) Serial.println("Nano: figyeles folyamatban, varj."); else visszaallasIndit("kezi parancs"); }   // 17
  else if (p == "nanof") { if (!wifiAktiv) Serial.println("Nano: a WiFi ki van kapcsolva ('wifi' parancs)."); else nanoFrissites(true); }
  else if (p == "wifi ki") wifiKi("kezi parancs");
  else if (p == "f") { Serial.println("GitHub-frissites ellenorzese..."); githubFrissites(true); }
  else if (p == "v") { diagKiir(); Serial.printf("Leghosszabb loop-lepes: %s, %lu ms\n", loopOk, (unsigned long)loopMax); nvs_stats_t ns; if (nvs_get_stats(nullptr, &ns) == ESP_OK) Serial.printf("NVS: %u / %u hely foglalt\n", (unsigned)ns.used_entries, (unsigned)ns.total_entries);
    Serial.printf("Nano: UID %s, beirt verzio %s, jelentett verzio: %s, fuggo csomag: %s%s, elozo (visszaallasi pont): %s\n",
                  nanoUid.length() ? nanoUid.c_str() : "(nincs parositva)", nanoNev(nanoVer).c_str(),
                  nanoProgVer >= 0 ? nanoNev(nanoProgVer).c_str() : (nanoUjProt ? "?" : "nem jelent (regi program?)"),
                  fuggoVer ? nanoNev(fuggoVer).c_str() : "nincs", fuggoVissza ? " (VISSZAALLAS)" : "",
                  elozoVer ? (nanoNev(elozoVer) + (elozoParticio() ? "" : " - SERULT/nincs meg")).c_str() : "nincs");
    Serial.printf("      jelentett sebesseg: %s, bootloaderben: %s, figyeles: %s, utolso valasz: %s\n",
                  nanoJelentSeb() ? (String(nanoSeb) + " km/h").c_str() : "nem jelent", nanoBootban ? "igen" : "nem",
                  figyFazis == 1 ? "eletjelre var" : figyFazis == 2 ? "stabilitas (2 perc)" : "nincs",
                  utolsoNemOk.length() ? ("MOST NEM " + utolsoNemOk).c_str() : "-"); }
  else if (p == "d0") { pref.begin("diag", false); pref.putInt("ind", 0); pref.putInt("bo", 0); pref.putInt("pa", 0); pref.putInt("wd", 0); pref.end(); Serial.println("Szamlalok nullazva."); }
  else if (p.startsWith("s ")) { sebKmh = p.substring(2).toFloat(); Serial.printf("Sebesseg: %.0f km/h\n", sebKmh); }
  else if (p.startsWith("t ") || p.startsWith("ts ")) {
    bool szembe = p.startsWith("ts ");
    int k; float v, m = 1200;
    if (sscanf(p.c_str() + (szembe ? 3 : 2), "%d %f %f", &k, &v, &m) >= 2 && k >= 0 && k < kamDb()) {
      // a kamera iranyaban (ha ismert, kulonben eszak fele) haladva, m meterrol; "ts" = a SZEMBEN halado iranybol
      float ir = kam(k).irany >= 0 ? kam(k).irany : 0;
      if (szembe) ir = fmodf(ir + 180, 360);
      double sLat = kLat(k) - m * cos(rad(ir)) / 111195.0;
      double sLon = kLon(k) - m * sin(rad(ir)) / (111195.0 * cos(rad(kLat(k))));
      simIndit(sLat, sLon, v, ir);
      Serial.printf("Szimulalt menet: kamera #%d (hatar %d, irany %s) fele, %.0f m-rol, %.0f km/h, haladas %.0f fok%s\n",
                    k, kam(k).maxspeed, kam(k).irany >= 0 ? String(kam(k).irany).c_str() : "mindket",
                    m, v, ir, szembe ? " (SZEMBOL)" : "");
    } else Serial.println("Hasznalat: t|ts <kamera#> <kmh> [m]   (kamera# a 'k' listabol vagy 0.." + String(KAMERA_DB - 1) + ")");
  }
  else if (p.startsWith("x ")) {
    double a, b; float v, c = 0;
    if (sscanf(p.c_str() + 2, "%lf %lf %f %f", &a, &b, &v, &c) >= 3) { simIndit(a, b, v, c); Serial.println("Szimulalt menet indul."); }
    else Serial.println("Hasznalat: x <lat> <lon> <kmh> <irany>");
  }
  else if (p.length()) Serial.println("Parancsok: ? ap m mg mk gs k kl t ts s x n | w1..w3 wl wifi | f (frissites) v (verzio) | nanoid nanof nanok nanov nanodfu atjaro");
}

void setup() {
  Serial.setRxBufferSize(2048);                         // 15: a laptop 1 KB-os D-kereteihez (atjaro); a begin ELOTT
  Serial.begin(115200);
  diagIndulas();
  pinMode(PIN_NANO_RST, INPUT);                         // a Nano fut, nem huzzuk le
  pinMode(PIN_LED, OUTPUT); pinMode(PIN_LED_BE, OUTPUT);
  digitalWrite(PIN_LED, LOW); digitalWrite(PIN_LED_BE, HIGH);
  NANO.begin(115200, SERIAL_8N1, PIN_NANO_RX, PIN_NANO_TX);
  GPS.setRxBufferSize(1024);
  GPS.begin(115200, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  gpsBeallit();
  delay(800);
  // sikeres GitHub-frissites utan indultunk? -> 3 hosszu narancs, es toroljuk a jelzot
  pref.begin("friss", false);
  int frissult = pref.getInt("uj", 0);
  if (frissult) pref.remove("uj");
  pref.end();
  if (frissult) { Serial.printf("\nFRISSITES MEGTORTENT (GitHub verzio %d) -> 3 hosszu narancs\n", frissult); haromHosszu('o'); }

  skBetolt();                                           // 36
  klBetolt();                                           // 34
  Serial.printf("\nESP_traffipax_38_1 (verzio %s) indul.", verNev(FW_SZAM).c_str()); Serial.printf("  Kamerak: %d (%s). Jelzes %.0f s-mal elotte, %.0f-%.0f m.\n",
                KAMERA_DB, klFej.jel ? klFej.nev : KAMERA_FORRAS, ELORE_S, TAV_MIN_M, TAV_MAX_M);
  diagKiir();                                           // ujraindulas oka + szamlalok (a legelso sor USB-n elveszhet)
  nanoBetolt();
  nanoIndulasiJelzes();                                 // 15: elmaradt 3 zold / 3 piros, fuggo csomag
  kmIndul();                                                          // 37
  menetNvsBe(); menetIndul(); menetAllapot();                                       // 24
  osszBetolt();                                                       // 30
  wifiIndit();
  telIndul();                                                         // 25
}

static inline void lepes(const char* n) {                // 30: melyik lepes tart a legtovabb egy korben?
  static unsigned long t = 0; unsigned long m = millis(), d = m - t; t = m;
  if (*loopMost && d > loopMax) { loopMax = d; loopOk = loopMost; if (d > 500) Serial.printf("loop: uj leghosszabb lepes: %s, %lu ms\n", loopMost, d); }
  loopMost = n;
}
void loop() {
  lepes("soros, GPS");
  nanoKorKezd();                                        // 18: blokkolas-figyeles (hamis "lefagyas" ellen)
  if (wifiAktiv) ArduinoOTA.handle();
  while (GPS.available()) {
    char c = GPS.read();
    if (c == '\n') { sor.trim(); if (sor.length()) nmea(sor); sor = ""; }
    else if (sor.length() < 120) sor += c;
  }
  while (NANO.available()) nanoBajtFeldolgoz(NANO.read());   // a Nano eletjelet figyeljuk (18: bajt-szinten is)
  static String be;
  while (Serial.available()) { char c = Serial.read(); if (c == '\n') { parancs(be); be = ""; } else if (be.length() < 250) be += c; }

  lepes("jelzes, rogzites, mentes");
  static unsigned long tE = 0;
  if (millis() - tE >= 200) { tE = millis(); simLepes(); ertekel(); nanoKuld();
    // 24: szimulacional 2000-01-01-tol szamolt ido, igy a naploban latszik, hogy proba volt
    if (!otaFut && telRec && !egysKi) menetLepes(fix && millis() - utolsoFix <= 3000, lat, lon, sebKmh, irany, sim ? 946684800UL + millis() / 1000 : gpsIdo);
    if (!otaFut) osszLepes(fix && millis() - utolsoFix <= 3000, lat, lon, sebKmh, telNano() ? telSzam(tT, "v") : -1, gpsIdo, gpsMag, gpsSat, sim || egysKi, telCam); }   // 30
  sajatLed();

  static unsigned long tK = 0;
  if (millis() - tK >= 2000) { tK = millis(); allapot(); }

  lepes("WiFi");
  if (wifiAktiv) wifiKezel();
  gpsFigyel();
  static unsigned long tHz = 0;
  if (millis() - tHz >= 1000) { tHz = millis(); rmcHz = rmcDb; rmcDb = 0; }
  if (wifiAktiv && WiFi.status() == WL_CONNECTED && !wifiVolt) {
    wifiVolt = true; Serial.printf("WiFi: %s  %s  RSSI %d\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
    frissKell = true; tFriss = 0;                       // uj kapcsolat -> egyszer megnezzuk a GitHubot
  } else if (WiFi.status() != WL_CONNECTED) wifiVolt = false;
  lepes("GitHub / Google");
  if (wifiAktiv && !otaFut) frissitesKezel();
  lepes("Nano");
  if (!otaFut) { nanoBootFigyel(); nanoAutoParosit(); nanoFigyel(); nanoFuggoKezel(false); nanoLefagyFigyel(); }   // 17: nano_frissito.h
  if (!otaFut) { menetUjraWifi(); menetChipFigyel(); jegyLep(); }   // 24, 38
  wifiIdozito();
  lepes("telefon");
  telLepes();                                           // 25
}
