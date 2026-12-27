# tempomat-esp

ESP32-C3 SuperMini traffipax-figyelmeztető (a motoros tempomat része) – önfrissítés a GitHubról.

- `traffipax/verzio.txt` – az aktuális kiadás száma (egyetlen egész szám). Az ESP induláskor ezt nézi meg.
- `traffipax/traffipax.bin` – az aktuális kiadás lefordított programja (az Arduino `*.ino.bin` fájlja, átnevezve).
- `traffipax/kamerak.csv` – a traffipaxlista (a 34.1-es programtól). Új kamera = egy új sor a végére: `szélesség, hosszúság, határ, irány, megjegyzés` (irány: -1 = mindkét irányból jelez). Módosításkor az első sor dátumát is írd át. Ehhez nem kell új program és `verzio.txt`-módosítás.
- `traffipax/forras/` – a kiadott verziók forrása (ESP + a hozzá tartozó Nano R4 LED-program).

**Kiadás szabálya:** a `.bin` és a `verzio.txt` mindig EGY commitban változik, a `verzio.txt` száma = a programban lévő `FW_VERZIO`, és mindig nagyobb, mint az előző.
A raw.githubusercontent.com legfeljebb 5 percig gyorsítótáraz: kiadás után 5 percig ne csatlakoztasd az egységet WiFi-re.

Fordítás (arduino-cli, esp32 core 3.3.12):

```
esp32:esp32:esp32c3:UploadSpeed=921600,CDCOnBoot=cdc,CPUFreq=160,FlashFreq=80,FlashMode=qio,FlashSize=4M,PartitionScheme=min_spiffs,DebugLevel=none,EraseFlash=none,JTAGAdapter=default,ZigbeeMode=default
```

Kameraadatok: OpenStreetMap (© OpenStreetMap közreműködők, ODbL) + ORFK/sajtó Trafibox-címek.
