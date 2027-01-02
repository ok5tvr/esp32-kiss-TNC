# OK5TVR • ESP32-S3 KISS TNC 0.23

APRS digipeater a iGate na ESP32-S3 pro Quansheng UV-K1 s Fusion a Baofeng UV-5R Mini s OpenUV. Komunikuje s KISS TNC. Webové rozhraní v češtině a angličtině ukazuje polohy stanic, přímý dosah a stav DIGI.

An ESP32-S3 APRS digipeater and iGate for Quansheng UV-K1 (Fusion) and Baofeng UV-5R Mini (OpenUV). The Czech and English web interface shows station locations, direct RF coverage and digipeater activity.

[![Mapa slyšených stanic APRS a poslední příjem na OK5TVR-10 / APRS station map and recent packets](docs/screenshots/map.webp)](docs/screenshots/map.webp)

[Galerie webového rozhraní / Web interface gallery](docs/screenshots/README.md)

## 0.23 • Světová mapa / World map

**CZ** Na záložkách Mapa a Cesty zvol Svět, Evropu, ČR, QTH nebo automatické přizpůsobení. Pro QTH nastav vlastní polohu nebo zajisti platnou GPS pozici. Volitelně zapni státy, hlavní města, souřadnice nebo síť Maidenhead. Popisky se mění s přiblížením. Zapni Měřit a klepni na dva body pro vzdálenost po povrchu koule a počáteční azimut od severu. Třetí klepnutí začíná nové měření. Vypnutím měření obnovíš otevírání odkazů na stanice.

**EN** Both maps support World, Europe, CZ, QTH and automatic fit. QTH needs a configured position or valid GPS fix. Enable countries, capitals, coordinates or Maidenhead as needed. Labels depend on zoom. Select Measure and tap two points for great-circle distance and initial true bearing. A third tap starts over. Turn off Measure to follow station links.

## 0.22.2 • APRS ACK

[Ovládání / Remote](docs/remote19.md) • Číslované dotazy a příkazy mají samostatné potvrzení příjmu. Numbered remote requests receive a separate acknowledgement.

## 0.22.1 • Veřejné dotazy / Public queries

Pro RF pošli zprávu DX nebo HELP na přesnou značku včetně SSID. Rozestup mezi dotazy je alespoň 10 s. HELP vypíše povolené dotazy. Veřejný přístup nezapíná APRS-IS ani správu.

Send DX or HELP to the full callsign including SSID. Allow 10 seconds between queries. HELP lists enabled queries. Public access does not enable APRS-IS or administrative commands.

## 0.22 • Objekty APRS / APRS objects

V záložce **Objekty** jsou čtyři nezávislé pozice. Pro převaděč zadej jedinečný název (1–9 znaků ASCII), symbol `/r`, skutečné souřadnice ve stupních a komentář (max. 43 znaků ASCII). Zvol RF, APRS-IS nebo obojí. Po uložení použij **Odeslat nyní** nebo zapni automatiku na 10–1440 minut. První automatická relace následuje za 60–150 s po změně či restartu. Do flash se ukládá jen změněné nastavení.

RF vyžaduje povolené TX a připojené TNC, vysílá přímo bez WIDE. APRS-IS vyžaduje aktivní iGate a ověřené spojení. Statické objekty používají čas `111111z` a fungují bez NTP. Před změnou názvu nebo kanálů použij **Stáhnout z mapy**. Automatika se vypne a ESP jednou zkusí odeslat zrušení. Pokud některý kanál chybí, po obnově spojení stažení zopakuj. Zařazení do fronty nepotvrzuje doručení.

**Objects** stores four independent static APRS objects. Set a unique ASCII name (1–9 characters), symbol (repeater `/r`), decimal coordinates and an ASCII comment (up to 43 characters). Save and send manually or schedule every 10–1440 minutes. First automatic send is staggered 60–150 seconds after changes or reboot. RF is direct and requires TX and TNC. APRS-IS requires a verified active iGate. Before renaming or changing channels, withdraw the object. This disables scheduling and tries each selected channel once. Retry after an outage. Queue acceptance does not confirm delivery.

## 0.21.1 • Přijaté příkazy / Received commands

[Diagnostika DX / DX diagnostics](docs/remote19.md) • Ovládání ukazuje posledních 24 požadavků, důvody odmítnutí a odpovědi. Remote shows the last 24 requests, rejection reasons and replies.

## 0.21 • Interaktivní mapa stanic / Interactive station map

Na hlavní mapě táhni myší nebo prstem. Přiblížení měň kolečkem, dvojklikem, dvěma prsty nebo tlačítky +/−. Klávesnice podporuje šipky, +/− a 0. Ruční pohled se při aktualizaci zachová a vypne sledování středu QTH. Přizpůsobit stanicím automaticky zahrne nové polohy. Jedním kliknutím na symbol otevřeš OpenStreetMap.

Drag to pan and use the wheel, double click, pinch or +/− to zoom. Keyboard controls are arrows, +/− and 0. Manual navigation survives data refresh and stops QTH centering. Fit stations follows new positions. Single-click a station symbol to open OpenStreetMap.

## 0.20 • Evropa / Europe

**CS** Na Mapě vyber Evropu pro přehled kontinentu. V nabídce Cesty zvol ČR, Evropu nebo Přizpůsobit trase. Mapu přibliž kolečkem, dvojklikem, tlačítky +/− nebo dvěma prsty. Posunuj tažením. Na klávesnici používej šipky, +/− a 0. Ruční pohled vydrží automatické obnovení dat. Výběr jiného paketu či změna filtrů přizpůsobí mapu novému výběru. Hranice a měřítko jsou orientační, při velkém přiblížení se přesnost nezvyšuje.

**EN** Select Europe on the station map for a continental overview. In Paths, choose CZ, Europe or Fit route. Zoom with the wheel, double click, +/− or pinch. Drag to pan. Keyboard controls are arrows, +/− and 0. The viewport survives automatic refresh and resets for a new packet or filter. Boundaries and scale are approximate.

Offline borders use [Natural Earth 1:50m Admin 0 Countries](https://www.naturalearthdata.com/downloads/50m-cultural-vectors/50m-admin-0-countries-2/) (public domain) with the existing Czech 1:10m outline. Worldwide coverage since 0.23. Run [scripts/europe.py](scripts/europe.py) with Natural Earth ne_50m_admin_0_countries.geojson and ne_50m_populated_places_simple.geojson to regenerate worldData23 and places23.

## 0.19 • APRS Remote Control

[Ovládání, příkazy a tisk karty / Setup, commands and printable card](docs/remote19.md)

Po aktualizaci je nové ovládání vypnuté. Kartu generuj jen v důvěryhodné síti. Remote control starts disabled. Generate the card only on a trusted network.

## 0.18.4 • GPS GGA / APRS path

**CS** Tracker ukazuje počet satelitů použitých pro výpočet a nadmořskou výšku v metrech ze zpráv GGA. Na GPS zapni RMC i GGA, ideálně 1 Hz. Po 6 s bez čerstvých údajů se zobrazí pomlčka. Výška se nepřidává do vysílaných paketů. Volba Přímo (výchozí), WIDE1-1, WIDE2-1 nebo WIDE1-1,WIDE2-1 platí jen pro majáky trackeru.

**EN** Tracker displays satellites used and altitude above mean sea level in metres from GGA. Enable both RMC and GGA at 1 Hz. Missing or expired values show a dash after 6 s. Altitude is display only. Direct (default), WIDE1-1, WIDE2-1 or WIDE1-1,WIDE2-1 apply to tracker beacons only.

## 0.18.3 • Tracker

Samostatná záložka Tracker ukazuje stav GPS, polohu, rychlost, kurz a připravenost TX. Zde nastav režim GPS, rychlost UART a případný pevný interval. Značka, symbol a povolení RF TX zůstávají v Nastavení.

The Tracker tab shows GPS status, position, speed, course and TX readiness. Set GPS mode, UART baud and fixed interval here. Callsign, symbol and RF TX permission remain in Settings.

## 0.18.2 • RGB LED

**CS** Nastavení → Radiostanice a TNC → RGB LED. Výchozí stav je vypnuto. Pro WS2812 ulož GPIO48 nebo GPIO38 podle desky. Jas 1–100 % (výchozí 8 %) lze před uložením vyzkoušet tlačítkem Test RGB bez vysílání. Zelená 100 ms znamená přijatý rámec AX.25 UI, červená 180 ms běžný TX a modrá 180 ms opakování DIGI. TX a DIGI označují úspěšné předání do TNC bez potvrzení RF. Při souběhu má DIGI přednost. Profil OTG má signalizaci deaktivovanou.

**EN** Settings → Radio and TNC → RGB LED. Off by default. Save GPIO48 or GPIO38 according to the board revision for one WS2812. Preview brightness (1–100 %, default 8 %) with Test RGB without transmitting. Green (100 ms) indicates AX.25 UI reception. Red (180 ms) indicates normal TX and blue (180 ms) DIGI forwarding. Both indicate successful TNC transfer without RF confirmation. DIGI takes priority. Disabled on the OTG profile.

## 0.18 • Cesty paketů / Packet paths · GPS tracker

**CS** V nabídce Cesty vyber paket nebo topologii. Hvězdička uzavírá použitou část AX.25. Zbývající požadavky WIDE nejsou průchozí stanice. Čárkovaná spojnice překračuje neznámou část, polohy jsou orientační. TX je předání do TNC, Echo je shoda do 30 s. RSSI patří poslednímu vysílači. Filtr a export pracují s posledními 2 000 příjmy v PSRAM nebo 100 v RAM, nejvýše za den. Souhrn používá 24 hodinových úseků včetně aktuálního. Po restartu začínají cesty znovu. Do NVS se zapisují jen ručně upravené polohy (32), automatické polohy (256 / 48) se učí z RF a dostupného APRS-IS. Ruční mají přednost v databázi. Poloha přímo v paketu má přednost pro jeho zdroj.

**EN** Select a packet or topology in Paths. The star ends the used AX.25 prefix. Unused WIDE requests are excluded. Dashed links span missing data. Positions are approximate. TX means handed to the TNC, Echo means a match within 30 s. RSSI belongs to the last transmitter. Filter and export cover up to 2,000 receptions in PSRAM or 100 in RAM within a day. Summary uses 24 hourly bins including the current one. Paths reset on reboot. Only manual locations (32) persist. RF and available APRS-IS reports populate a volatile cache (256 / 48). Manual overrides win except for the selected packet's own source fix.

| ESP32-S3 | GPS TX → UART1 RX |
|---|---|
| Drátek N16R8 / DevKitC-1 | GPIO4 |
| ESP32-S3-USB-OTG | GPIO47 (FREE_5) |

**CS** Spoj GND, napájej podle dokumentace modulu, UART pouze 3,3 V. GPS RX nech volný. Tracker → GPS → Pouze příjem GPS, obvykle 9600 8N1. Ověř polohu a zvol mobilní symbol a vlastní SSID. Pro tracker vyber SmartBeaconing nebo pevný interval (minuty majáku) a povol TX. Vysílá zvolenou cestou po prvním platném RMC a nahrazuje statický maják. Bez nového platného RMC po 6 s přestane vysílat polohu. Pod 5 km/h interval 30 min, od 90 km/h 60 s, mezi nimi 5400 / rychlost v km/h sekund. Zatáčka od 25° + 400 / rychlost, minimálně 30 s. Pokrytí zůstává vztaženo k pevnému QTH. Pro mobilní provoz vypni DIGI, pokud ho nechceš používat.

**EN** Use common GND, module-rated power and 3.3 V UART. Leave GPS RX open. Start with GPS monitor, usually 9600 8N1. Check the position, mobile symbol and SSID. Select SmartBeaconing or fixed beacon minutes and enable TX. Tracker beacons replace static ones starting with the first valid RMC. Fix expires after 6 s. Below 5 km/h the interval is 30 min, from 90 km/h 60 s, otherwise 5400 / speed in km/h seconds. Turns require 25° + 400 / speed and at least 30 s. Coverage remains relative to fixed QTH. Disable DIGI separately for tracker-only use.

## 0.17 • Přehled a provoz vzdáleného DIGI / Remote station dashboard

- Přehled zobrazuje stav spojení, čas, teplotu čipu, paměť, 24hodinový souhrn, mapu, graf a posledních deset přijatých APRS paketů po filtraci (zkrácené řádky).
- Stanice uvádějí RSSI posledního zobrazeného paketu. U přeposlaného paketu patří poslednímu vysílači. Pomlčka znamená chybějící údaj. Wi-Fi RSSI je samostatná hodnota.
- Standardní Fusion v7.0.0 ani běžný datový rámec KISS nepředává RSSI. Pro experimentální měření na Quanshengu použij [KISS RSSI pro Fusion](extras/Fusion.md). USB příjem i vysílání fungují i bez této úpravy. Kabelový Baofeng zůstává bez RSSI.
- Mapa nabízí střed na QTH, vzdálenosti 10/25/50/100/150 km, přímé spojnice, odlišení přeposlaných poloh a maxima v sektorech 10°. Trasy a četnost používají přímé pozice z archivu pro vybraný interval. Mezery nad hodinu a různé běhy ESP se nespojují. Barva buňky udává počet poloh v aktuálním přiblížení, nikoli sílu signálu. Online podklad je volitelný. Při zapnutí prohlížeč kontaktuje tile.openstreetmap.org a odhalí oblast mapy. Při chybě se zobrazuje offline obrys.
- Servis sleduje předání do TNC a shodu během 30 s podle otisku zdroje, cíle a obsahu, s vlastní značkou a dalším použitým DIGI v trase. Započítá nejvýše jednu odezvu na předání. Jde o nepřímý ukazatel, nikoli potvrzení doručení. Čas TX je odhad pro všechny úspěšně předané rámce včetně 300 ms náběhu, bez korekce na bit stuffing.
- Dostupnost počítá sekundové vzorky ve 24/168 hodinových úsecích včetně probíhajícího. Události (50), souhrny dostupnosti a účinnost jsou od startu v RAM. Výpadky napájení bez běžícího ESP se nezapočítají. Důvody osmi posledních startů zůstávají v NVS. Volitelná kontrola internetu do restartu zkouší TCP 1.1.1.1:443 každé dvě minuty. Blokovaný cíl neprokazuje výpadek celé sítě.
- Po dvou automatických restartech bez stabilizace se TX pozastaví. Po kontrole stanice použij Servis → Obnovit TX. Běžné Fusion ověří DTR, upravená aplikace přidává odpověď na dotaz po delším klidu. Kontrola USB nedokazuje příjem RF. Externí reset dál vyžaduje vlastní obvod a QTH_RESET_GPIO.

**English.** Dashboard shows the last 24 hours, status, packet chart, map and recent RF packets.
The optional [Fusion v7 app](extras/Fusion.md) adds last-hop RSSI and an application heartbeat. Missing readings are shown as a dash.
Map overlays use direct fixes for tracks, density and sector maxima. Online OSM tiles disclose the viewport and are opt-in.
Service tracks up to 50 events and hourly availability samples for the current boot only. Internet checks are optional TCP attempts to 1.1.1.1:443 every 120 seconds.
A matching used path within 30 seconds suggests another relay, not end-to-end delivery. Two unsuccessful recovery restarts pause TX until operator review.

## 0.16.1 • Radiostanice a TNC / Radio and TNC

Pro spojení s rádiem se používá výhradně kabel. Při přechodu ze zrušeného profilu 2 se nastaví kabelový Baofeng s vypnutým TX. Wi-Fi pro web a APRS-IS zůstává aktivní podle konfigurace.

V **Nastavení → Radiostanice a TNC** vyber jeden profil. Po uložení se ESP restartuje.
Výchozím profilem i při přechodu z verze 0.15 je Quansheng. Před OTA zálohuj konfiguraci a po OTA obnov stránku (Ctrl+F5).
Při změně profilu web vypne TX včetně automatického beaconu, RF telemetrie a opakování. Začni příjmem a zkontroluj nastavení před opětovným povolením TX.

| Profil / Profile | Připojení / Link | Aplikace v rádiu / Radio app |
| --- | --- | --- |
| Quansheng UV-K1 | USB CDC 36B7:FFFF IF0, DTR ON, RTS OFF | Fusion KISS TNC |
| Baofeng UV-5R Mini · kabel | K1 USB-UART, 115200 Bd, 8N1, port 0 | [OK1CDJ SOFT TNC](https://github.com/ok1cdj/UV-5R-Mini-TNC) |
| Generic KISS | USB-UART, 9600 / 19200 / 38400 / 57600 / 115200 Bd, 8N1 | KISS port 0–15 |

### UV-5R Mini • programovací kabel K1

1. Na rádiu s Open UV-5R Mini nainstaluj [SOFT TNC](https://megathelegend.github.io/Open-UV5R-Mini/remote.html?add=ok1cdj/UV-5R-Mini-TNC#apps). Použij verzi s diagnostikou D/d, např. 0.94. Zavři programovací aplikaci na PC.
2. Nastav VFO na lokální APRS frekvenci (v ČR 144,800 MHz), simplex bez tónů. Spusť SOFT TNC, tlačítky UP/DOWN vyber **VFO**. Režim přenosu zvuku přes # nech vypnutý. Tlačítko 0 se týká Bluetooth.
3. Dvojitý konektor K1 zapoj do boční zásuvky Baofengu. USB konec programovacího kabelu připoj k USB Host ESP32-S3. U Drátku použij napájený nativní host a vhodnou datovou redukci pro konektor kabelu. Port USB-UART desky je určen pro konzoli. Rádio napájej samostatně.
4. V ESP vyber kabelový profil Baofeng. Ovladač zkouší rozhraní 0 převodníků CH340 (1A86:7523), CH341 (1A86:5523), CP210x (10C4:EA60) a klasického PL2303HX (067B:2303). Jiné revize, HXN a klony mohou mít odlišné řízení. Poslední USB VID/PID a stav jsou v nastavení.
5. ESP si vyžádá diagnostiku příkazem KISS D a ukončí ji příkazem d. Bez odpovědi nepovolí předávání TX. Zkoušku opakuje po delším klidu. Generic KISS tuto kontrolu nemá.
6. **Test příjmu** čeká na další datový rámec. Pak ověř značku, polohu, frekvenci a povolení TX. **Test TX** po potvrzení skutečně odešle uložený beacon. Přenos do TNC nezaručuje odvysílání, ověř jej druhým přijímačem.

Při vypnuté automatické obnově lze spojení obnovit přes Servis → Restart TNC. Sleduj počty relací, chyb, vynechaných rámců a volnou paměť.

**Stav testů.** Nové profily jsou experimentální. Před bezobslužným provozem ověř příjem, TX, odpojení kabelu, návrat aplikace po výpadku napájení a současný provoz s Wi-Fi. ESP samo nespustí aplikaci v rádiu.
Pro lokální sestavení použij čistou konfiguraci SDK. Starý vygenerovaný sdkconfig.dratek, sdkconfig.otg nebo sdkconfig.devkit před sestavením zálohuj mimo projekt a nech znovu vytvořit.

### English quick start

Radio links are wired only. Retired profile 2 migrates to the wired Mini with TX disabled. Select one link in **Settings → Radio and TNC** and save. Existing installations default to Fusion. New links are experimental.
For a wired Mini, start OK1CDJ SOFT TNC with D/d diagnostics, choose VFO on the local simplex APRS frequency, leave audio streaming off and connect the K1 programming lead to the ESP USB host. Power the radio separately. ESP checks the app before enabling the TX path.
Test reception first. The TX test sends a real position beacon after confirmation. Verify it on another receiver and test recovery after a power cycle. Use a fresh SDK configuration when upgrading local builds.

## Quansheng UV-K1 • Zapojení USB-C / USB-C wiring

![Zapojení ESP32-S3, splitteru i-tec, stanice Quansheng a zdroje 5 V](docs/usb-c.svg)

Pro zapojení vyzkoušené na OK5TVR-10 s deskou **Drátek ESP32-S3 N16R8** a profilem `dratek` použij [i-tec USB-C Cable Splitter Audio/Data + Power Delivery 100W](https://i-tec.pro/produkt/c31dualsplittercblpd/) (`C31DUALSPLITTERCBLPD`). Přídavnou zásuvku USB-A nepotřebuješ.

1. **ESP32-S3** – společnou zástrčku rozbočovače zasuň do nativního portu **USB / OTG**. USB-UART nech při tomto zapojení volný.
2. **PD / napájení** – do větve se symbolem napájení připoj stabilizovaný zdroj **5 V**. Údaj 100 W označuje maximální výkon rozbočovače. Nepřipojuj současně další zdroj 5 V do desky.
3. **Audio/Data / stanice** – na Quanshengu UV-K1 spusť ve Fusion režim **KISS TNC**. Větev se symbolem sluchátek propoj s USB-C stanice datovým kabelem USB-C ↔ USB-C.
4. **Kontrola** – ve webovém rozhraní ověř stav **USB · DTR aktivní**. Ve Fusion 7.0.0 stiskni v KISS TNC tlačítko **2** pro test příjmu přes USB bez vysílání na RF.

Pokud ESP běží, ale rádio se nepřipojí, ověř označení obou větví a datový kabel. Samotné nabíjení stanice nepotvrzuje přenos dat.

**English.** For the OK5TVR-10 setup, plug the splitter into the Drátek board’s native USB-C OTG port. Connect a regulated **5 V** supply to **PD** and the UV-K1 to **Audio/Data** with a USB-C data cable. Leave USB-UART disconnected and avoid a second power source. Start Fusion KISS TNC and check for active DTR in the web interface.

## 0.15 • Pokrytí a čas / Coverage and time

V Pokrytí je výchozí klouzavé okno 24 h. Lze zvolit 1, 6, 12 nebo 24 h a souhrn od startu.
RX bez duplicit, přímo a přes DIGI, unikátní značky včetně SSID, opakování, duplicity, přímý dosah po 10°, TOP 10 a hodinový graf.
Průměr vychází z poslední přímé polohy každé značky. DX používá nejvzdálenější přímou polohu.
Od startu zůstávají celkové čítače a maxima v RAM, graf pokrývá nejvýše 24 h a žebříčky závisejí na dostupné historii.

DIGI běží i bez internetu. Pro samostatný AP vypni iGate a nech SSID prázdné.
Po připojení k síti se ESP pokusí získat UTC z pool.ntp.org nebo z nastaveného místního NTP serveru.
Do synchronizace lze převzít čas z prohlížeče v Pokrytí. Zkontroluj hodiny počítače.
Bez UTC se používá čas od startu. Po restartu se započtou jen běhy se známou vazbou na UTC, jakmile je znám i aktuální čas.
Změna značky nebo polohy QTH oddělí historii. Po aktualizaci obnov stránku pomocí Ctrl+F5.

Flash je ve výchozím stavu aktivní. Vyhrazeno 480 × 4096 B od 0x620000 za OTA.
Na starší tabulce OTA se oblast kontroluje před použitím. Před instalací zálohuj vlastní data a nepoužívej tuto oblast pro jiné účely.
Kruhový archiv uchovává až 60 480 událostí. Nenaplněné bloky kapacitu snižují.
Zápis po hodině s daty nebo po 126 událostech, nejdříve za 45 s, navíc ukotvení času po synchronizaci.
Při jednom zápisu za hodinu se sektor znovu maže po 20 dnech. Výpadek napájení může ztratit dosud nezapsanou dávku.
CRC32 a zpětné čtení odhalí poškození, nezajišťují utajení. Značky, poloha a časy mohou zůstat čitelné i déle než 24 h.
Volba Jen RAM zastaví další ukládání historie, staré záznamy nesmaže. Použije hodinové intervaly s omezenými statistikami.
Fronta a pracovní blok zabírají 8 896 B staticky, čtení navíc dočasně 4 KiB. Web provozuj jen v důvěryhodné síti.

**English.** Coverage defaults to a rolling 24-hour window. Select 1/6/12/24 hours or since boot.
RF works offline. Disable iGate and clear the SSID for AP-only operation. Use local NTP or set UTC from a trusted browser.
Previous sessions need a time reference on both sides of a reboot. Without one only current uptime is reliable.
The optional 1.875 MiB ring stores unencrypted calls, positions and event metadata, never message bodies or passwords.
Up to 126 events per CRC-checked sector, normally flushed hourly or when full. Power loss may discard pending events.
RAM-only mode limits statistics to coarse buckets and does not erase existing history. Restrict HTTP access to trusted networks.

## 0.14 • Měření přímého dosahu / Direct coverage

- Nastavení → Poloha a beacon → Používat zadanou polohu. Pro vzdálenost a azimut je potřeba skutečná poloha QTH. Automatický beacon, TX ani připojení k internetu nejsou pro měření potřeba.
- Pokrytí měří příchozí rámce RF UI 03/F0 před filtrem iGate. Započítá RFONLY i NOGATE, ale pravidla jejich předávání se nemění. Nezapočítává vlastní zdroj, TCPIP/TCPXX ani zapouzdřené pakety. Záložka Stanice nadále vychází z filtru iGate, počty se proto mohou lišit.
- Přímý příjem znamená cestu bez použitého kroku H. Nevyužitý WIDE1-1 tedy nevadí. Stejná data se stejným zdrojem a cílem v okně 30 s počítáme jednou (96 položek). Pokud je první kopie přes DIGI, přímá kopie dostane přednost. Sousedé se počítají ze všech kopií přes DIGI před deduplikací.
- Graf ukazuje maxima po sektorech 10° ve zvolených hodinových úsecích od startu včetně aktuálního. Vzdálenost ukládáme v metrech, přesnost závisí na přijaté poloze. Zpráva bez polohy ani souřadnice 0,0 nezvětší dosah. Jde o pozorované přímé příjmy, nikoli o zaručený dosah vysílače.
- Mapa → Pouze přímé polohy má vlastní paměť až 64 značek a stejnou volbu období jako Pokrytí. Zobrazuje poslední přímou polohu, která může být u pohybující se stanice jiná než maximum v grafu. Přehled se načítá po 15 sekundách. Data v RAM se restartem vymažou.

Set the QTH coordinates and enable the configured position for distance and bearing. The coverage view measures RF before iGate filtering, prefers direct copies, and ignores relayed positions for range. The map retains the latest direct position per station. The plot shows sector maxima. The shared interval selector includes the current partial hour. History is kept in RAM until reboot.

## 0.13 • Bulletiny / Bulletins

Samostatná záložka vedle Zpráv rozlišuje obecné bulletiny BLN0–9, skupiny (např. BLN4WX) a oznámení BLNA–Z. Zobrazuje posledních 16 položek v RAM podle odesílatele a adresy. Opakování stejného textu aktualizuje čas a zdroj, nový text nahradí předchozí. Číslo v nabídce zmizí po otevření všech bulletinů. Přijímá RF a bulletiny doručené připojeným serverem APRS-IS. Filtr serveru se nemění. Nepřenáší je z IS na RF. TX označuje vlastní rámec přijatý do fronty.

The Bulletins tab separates general and group bulletins and announcements from messages. It keeps up to 16 entries in RAM, keyed by sender and addressee. Repeats refresh the last source and time. Only bulletins actually delivered by the APRS-IS server are shown, with no change to the server filter and no bulletin forwarding from IS to RF.

## 0.12 • Web CS / EN

Jazyk zvol vpravo nahoře. Přepnutí neodešle formulář ani nerestartuje rádio. Volba je uložená v prohlížeči. Výchozí obrazovka s obrysovou mapou ukazuje poslední stanice a stav DIGI. Kliknutím na stav TX v záhlaví otevřeš Servis včetně zastavení TX, diagnostiky, záloh a OTA. Nastavení 0.11 se nemění. Po OTA obnov stránku Ctrl+F5.

Choose CS or EN at the top right. Language is stored in this browser. Switching preserves unsaved fields. The offline map shows recent stations and DIGI activity. Select the TX indicator to open Service for TX stop, diagnostics, backups and OTA. The 0.11 configuration is preserved. Refresh the page after OTA.

Inspirace navigací / Navigation inspiration · [APRS & Packet](https://github.com/michalsiman/aprs-kiss-app).

## 0.11 • DIGI na vzdáleném QTH

### Instalace a návrat

Před nasazením vypni TX v konfiguraci a otestuj zařízení s místním přístupem. Z 0.10 lze nahrát přes web odpovídající *-ota.bin a obnovit stránku Ctrl+F5. Převezme se cfg7, změny se ukládají do cfg11. Starší verze při návratu opět čte staré nastavení včetně TX. Ověř vlastní značku, frekvenci a vypni další DIGI v rádiu.

**OTA nemění bootloader.** Pro automatický návrat po chybném startu je na starších instalacích potřeba jednorázově přes USB nahrát také nový bootloader (kompletní obraz profilu na offset 0). Sloučený obraz může přepsat NVS. Nejprve si zaznamenej konfiguraci a přístupové údaje. Nepoužívej kompletní obraz ve webovém OTA. Při lokálním sestavení s existujícím sdkconfig zkontroluj CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y. OTA zkus až po ověření funkčního výchozího obrazu. Nová aplikace ve stavu PENDING_VERIFY po 30 s potvrdí běh úloh USB a telemetrie. Restart před potvrzením vrací předchozí platnou aplikaci, pokud je dostupná. Tato zkouška nepotvrzuje dostupnost Wi-Fi ani RF. Ruční návrat vyžaduje druhou platnou aplikaci.

### Nastavení a dohled

- Fill-in zapíná WIDE1-1 a vlastní značku, Wide navíc WIDE2-2 a WIDE2-1. RX iGate vypne TX a zapne RF → IS. Všechny profily vypnou IS → RF. Změny lze před uložením upravit. Záložní server je volitelný, používá stejný port a při novém připojování se střídá s hlavním.
- Fronta 8 položek upřednostňuje DIGI, zprávu, IS → RF, beacon a telemetrii. Při zaplnění může vytlačit nižší prioritu. DIGI čeká alespoň 200 ms, po 5 s expiruje a při zachycení stejného rámce s dalším použitým krokem se zruší. Ostatní expirují po 15 s. Odstup 500–4000 ms (výchozí 1200), max. 1–60 pokusů za klouzavých 60 s (výchozí 20). Při překročení limitu se čekající dávka zahodí. O přístupu ke kanálu rozhoduje TNC.
- Diagnostika uvádí důvody odmítnutí v posledních událostech. OWN je vlastní zdroj, LOOP vlastní značka v cestě, NO HOP vyčerpaná cesta, PATH nevyhovující cesta, INET internetová cesta, DUPE duplicita, CANCEL zrušená kopie. Zastavení TX se ukládá do NVS a vyprázdní frontu. Nevypne již odeslaný rámec v TNC. Export nastavení neobsahuje tajné údaje. HTTP používej jen v důvěryhodné síti nebo přes VPN.
- Dohled sleduje běh USB Host, obsluhy CDC, telemetrie a aktivního síťového klienta. Klid na kanálu není závada. Po 10 minutách bez rámců se kontroluje odpověď na DTR. Při chybě se znovu otevře CDC. Po 45 a 150 s bez spojení se obnoví logický USB port. Neodpojí externí VBUS. Po 360 s bez USB nebo při zaseknutí sledované úlohy lze automaticky restartovat ESP nejvýše dvakrát, rozpočet se obnoví po 15 minutách stabilního provozu. Posledních 8 příčin resetu zůstává v NVS. Dohled není nezávislý hardwarový watchdog.
- Volitelný externí RESET je standardně vypnut. Pouze pro vlastní hardware lze při kompilaci definovat QTH_RESET_GPIO pro aktivní vysoký impuls 700 ms na vhodný externí ovladač resetu, ručně nebo po 240 s bez USB. GPIO nenapájí rádio.
- Statistiky jsou v RAM od startu, 24 hodinových úseků včetně aktuálního. Aktuální pravidla měření viz 0.14. Přehled sousedů vychází z poslední použité adresy v cestě, která může být alias. Limity jsou 24 sousedů, 64 opakovaných zdrojů, 128 unikátních RF značek, 32 stanic na mapě a 100 úspěšných předání DIGI do USB.
- Před odjezdem z QTH vyzkoušej studený start včetně návratu Fusion do KISS, provoz bez sítě, odpojení a připojení rádia, omezení provozu, funkci STOP po restartu a ověř RF druhým přijímačem.
## 0.10 • Mic-E a pohyb

Přehled RF zobrazuje rychlost v km/h, kurz pohybu ve stupních se světovou stranou a výšku v metrech. Dekóduje Mic-E (aktuální i starší GPS data), běžné i komprimované polohy, výšku z Mic-E a /A=. U Mic-E s omezenou přesností ukazuje střed oblasti. Údaje patří k poslední poloze. Nová poloha bez některého údaje ho vymaže, zpráva bez polohy ho zachová. Pomlčka znamená chybějící údaj.

## 0.9 • Slyšené stanice

Přehled 32 stanic po filtraci a deduplikaci RF, řazení, přímý příjem a vzdálenost od QTH. Mapa a přehled používají poslední známou polohu a symbol z běžných nebo komprimovaných hlášení ! = / @. Offline PNG tabulky 24 px od [Hessu OH7LZB](https://github.com/hessu/aprs-symbols), viz [autoři a licence](APRS-COPYRIGHT.md).

## 0.8 • Symboly APRS

V Nastavení → Poloha a beacon zvol grafickou předvolbu nebo zadej dva znaky. První určuje základní (/) či alternativní (\) tabulku nebo overlay 0–9, A–Z. Druhý znak rozlišuje velikost písmen. Význam kombinace ověř v [seznamu APRS](https://www.aprs.org/symbols/symbols-new.txt). Pro Fill-in vyber **1#** a zvlášť nastav WIDE1-1 a TX. Náhled nic nevysílá. Konfigurace 0.7 zůstává zachována.

## 0.7 • Digipeater pro pozemní APRS

Z 0.4–0.6 použij OTA soubor svého profilu a po restartu Ctrl+F5. Před aktualizací vypni TX. Nastavení WIDE1-1 a WIDE2-1 se přebírá. WIDE2-2 a vlastní značka jsou nové, výchozí stav je vypnuto. Na zařízení nepouštěj další DIGI současně.

| Volba | Chování |
| --- | --- |
| Fill-in | Pouze WIDE1-1 na první pozici bez předchozího opakování. Další cesta zůstává. |
| Pouze WIDE2-1 | Spotřebuje jeden zbývající krok WIDE2-1. Zachovává dosavadní volbu. |
| WIDE2-2 i WIDE2-1 | Přidá vlastní značku s bitem H před WIDE2-1, nebo spotřebuje poslední WIDE2-1. Zahrnuje předchozí volbu. |
| Přes vlastní značku a SSID | Označí vlastní adresu jako použitou jen tehdy, je-li první nepoužitá. |

Pro místní doplnění pokrytí povol jen Fill-in. Širokoplošný provoz koordinuj s ostatními správci. Zařízení nekontroluje místní plán sítě. Nikdy nepřeskakuje nesplněný krok. Příklad pro OK5TVR-10 (hvězdička označuje poslední použitou adresu):

- WIDE1-1,WIDE2-1 → OK5TVR-10*,WIDE2-1
- WIDE2-2 → OK5TVR-10*,WIDE2-1
- OK1ABC*,WIDE2-1 → OK1ABC,OK5TVR-10*
- WIDE1-1,RFONLY → OK5TVR-10*,RFONLY (bez přenosu do APRS-IS)

DIGI pracuje nad KISS portem 0, UI 03/F0, 1–256 bajtů dat, nejvýše 8 adres VIA. Binární data zůstávají beze změny. FCS spravuje rádio. DIGI odmítne chybnou posloupnost H, opakování vlastní značky, vlastní zdroj a vložení deváté adresy. Duplicitní pakety rozpoznává nezávisle na cestě po dobu 30 sekund od přijetí do TX fronty (128 položek). Zápis do USB není potvrzení vysílání. Čítač DIGI → USB zahrnuje jen úspěšné zápisy. Čítač Filtrováno patří vstupnímu filtru iGate, takže se může zvýšit i při úspěšném DIGI. Vysílání stále podléhá frontě a časování TNC.

Rozsah je běžná dvouskoková síť New-N. Firmware neobsluhuje jako další krok WIDE3 až WIDE7, regionální SSn-N, RELAY, TRACE ani prosté WIDE. Nezkracuje ani neomezuje součet kroků v dalších adresách. Neposkytuje obecné AX.25 spojované služby. Ověření pravidel není certifikací celého rádia.
Podklady: [APRS 1.2](https://ham.packet-radio.net/packet/aprs-wb2osz/APRS12b.pdf), [APRS-IS](https://www.aprs-is.net/IGateDetails.aspx).

## 0.6 • Mapa ČR a provozní grafy

Z verze 0.4 nebo 0.5 nahraj přes web pouze odpovídající soubor *-ota.bin, například dratek-ota.bin. Po restartu obnov stránku Ctrl+F5. Při upgradu z 0.5 zůstává nastavení včetně povoleného TX. Aktualizaci prováděj v důvěryhodné síti s vypnutým vysíláním.

- Mapa běží bez internetu. Obrys ČR je zjednodušený [Natural Earth 1:10m Admin 0 Countries](https://www.naturalearthdata.com/downloads/10m-cultural-vectors/10m-admin-0-countries/) (public domain). Deset orientačních měst, QTH, přijaté polohy a měřítko. Přepínač přizpůsobí rozsah stanicím i mimo ČR. Externí mapa se otevře pouze po kliknutí.
- Osm grafů má 120 vzorků v RAM od startu, jeden za minutu i při vypnutém vysílání. První vzorek je od startu. Po restartu se historie vynuluje. První tři grafy jsou minutové přírůstky. Teplota je teplota čipu (rozsah 10–80 °C), nikoli okolí. Doba běhu je uvedena v sekundách. Počet různých zdrojových značek včetně SSID za posledních 30 minut se počítá po filtrech a vyloučení vlastních paketů, maximálně 128. Chybějící údaje mají pomlčku.
- Pět standardních kanálů T# zůstává stejných. Komentář přidává U (minuty od startu), N (stanice), T (°C) a V (volty). Neplatná měření T nebo V se vynechají. Přijímače nemusí údajům v komentáři automaticky vykreslovat grafy.

### Napětí na Drátek N16R8 a DevKit

Výchozí stav je vypnuto. S odpojeným napájením zapoj měřenou 5V větev přes 20 kΩ na GPIO1 a od GPIO1 přes 10 kΩ na společnou GND. Doporučené odpory 1 %, volitelně 100 nF mezi GPIO1 a GND. Při 5 V musí být ve středu přibližně 1,67 V. Před připojením na GPIO ověř multimetrem. Nenechávej dělič pod napětím při vypnutém ESP32. Nikdy nepřipojuj 5 V přímo na GPIO. Zapni měření ve webovém nastavení a ulož. Bez děliče může volný vstup měřit náhodné hodnoty.

Originální [ESP32-S3-USB-OTG](https://dl.espressif.com/dl/schematics/SCH_ESP32-S3_USB_OTG.pdf) má vlastní dělič 270 kΩ / 100 kΩ na ADC_HOST_VOL. Měření je v profilu otg automatické, externí dělič nepřidávej. Údaj je orientační, nevypovídá o napětí baterie radiostanice. Při nedostupné kalibraci ADC se napětí nezobrazí.

## 0.5 • Telemetrie APRS

Z 0.4 použij v sekci Aktualizace OTA soubor svého profilu, například dratek-ota.bin. Nastavení 0.4 včetně dříve povoleného vysílání zůstává, oba nové výstupy telemetrie jsou vypnuté. Po restartu obnov web (Ctrl+F5). V Nastavení zvol interval 5–180 min (výchozí 30) a cestu. Pro přímý přenos do APRS-IS zapni iGate. Pro rádio povol RF TX. Pokud zvolíš obě cesty, může na APRS-IS dorazit stejný vzorek přímo i přes okolní bránu.

První zpráva T# přijde na řadu po 60 s. PARM, UNIT, EQNS a BITS se posílají s odstupem 15 s od 75. sekundy, znovu po 12 hodinách. Odeslat vzorek vyžádá T# ihned a posune další interval. Při výpadku obou cest zkouší firmware další pokus po minutě. Na nedostupnou cestu se vzorek zpětně nedoplňuje. Pořadí 000–999 začíná po restartu od nuly.

| Kanál | Význam |
| --- | --- |
| RX | Přijaté platné RF pakety po filtraci a potlačení duplicit |
| TX | Úspěšné zápisy KISS do USB, včetně telemetrie |
| IS | Řádky paketů zapsané do TCP včetně přímé telemetrie |
| Heap | Volná interní paměť v KiB |
| WiFi | Absolutní hodnota RSSI domácí Wi-Fi, EQNS převede na záporné dBm. 0 znamená nedostupný údaj. |

První tři hodnoty jsou přírůstky od posledního zařazení vzorku. Maximum každého kanálu je 255. Osm bitů zleva označuje připojení TNC, IP domácí sítě, ověřené APRS-IS, povolení TX, WIDE1-1, WIDE2-1, IS → RF a automatický beacon. Jednička znamená aktivní stav. Počítadla telemetrie na webu udávají počet vzorků vložených do front pro daný výstup. Nejde o potvrzení příjmu.

Quansheng UV-K1(8) s Fusion 7.0.0 v režimu KISS TNC. Webové ovládání, Wi-Fi, USB Host CDC-ACM, APRS iGate a digipeater. ESP32-C5 nemá potřebný USB Host.

## Přechod z 0.3

**První instalace 0.4 přes USB.** Zálohuj nastavení. Změnila se tabulka oddílů na dva 3 MiB sloty a otadata. Pro Drátek vyber artefakt OK5TVR-dratek a nahraj celý dratek.bin od adresy 0x0 přes UART. Zápis celého obrazu přepíše i NVS. Nový klíč najdeš na sériovém monitoru. Při aktualizaci přes PlatformIO před sestavením přesuň starý sdkconfig.dratek mimo projekt, odstraň vygenerovaný adresář .pio/build/dratek a ověř novou tabulku oddílů. Nepřenášej starý sdkconfig do nové verze.

**Další aktualizace OTA** probíhají v sekci Aktualizace OTA. Použij jen soubor odpovídající profilu, například dratek-ota.bin. Ověř SHA256 z artefaktu. Při zápisu neodpojuj napájení. Kontroluje se formát aplikace, název projektu a profil. Firmware nemá kryptografický podpis ani automatický návrat po nezdařeném startu. Nech si dostupný UART pro obnovu. Nikdy nepoužívej web mimo důvěryhodnou síť.

## Funkce a omezení

- Po první instalaci je RF TX vypnutý. Po uložení nastavení zůstává volba v NVS i po restartu a OTA. Zapni pouze s vlastní oprávněnou značkou, volným SSID a na vhodné frekvenci. V rádiu povol TX a vypni další DIGI a beacon.
- Vlastní zprávy a beacon jdou přímo na RF bez cesty. Běžné zprávy mimo ovládání jsou jednorázové bez automatických ACK a opakování. Historie uchovává 16 zpráv. USB TX znamená předání TNC, skutečné vysílání kontroluj druhým přijímačem. Časování a limity viz verze 0.11.
- RF → IS posílá přes ověřené přihlášení. IS → RF vyžaduje současně RF TX a oba směry. Přenáší jen adresované zprávy v zapouzdření třetí strany pro stanice přímo slyšené do 30 minut. Blokuje místní odesílatele, příjemce zaznamenané přes internet, zakázané cesty a opakované zprávy. Rozhoduje podle aktuální paměti a dostupného datového toku serveru. Po restartu je paměť prázdná.
- Poloha v desetinných stupních, západ a jih záporně. Zadej dvojici tabulka/symbol, například /# nebo /-. Automatický beacon se poprvé zařadí 30 s po připojení TNC, další po 5–180 min. Komentář má nejvýše 50 bajtů.
- Mapa je lokální souřadnicová síť s odkazy do OpenStreetMap. Uchovává poslední polohy v tabulce 32 stanic. Podporuje nekomprimované APRS polohy !, =, / a @ bez nejednoznačnosti. Podporuje také komprimované polohy a Mic-E.
- Testování začni s vypnutým TX a klávesou 2. Před zapnutím automatických funkcí ověř ruční beacon druhým přijímačem. Zprávy používej ideálně v ASCII.

Připojuj pouze testovanou stanici. V profilu Fusion otevírá pouze 36B7:FFFF, rozhraní 0. VID/PID identifikuje typ zařízení, nikoli spuštěnou aplikaci.
Vypni ve stanici automatický beacon a DIGI, pokud chceš čistě poslechový test.

## Výběr desky

| Profil | Deska | Flash | USB Host |
| --- | --- | --- | --- |
| **dratek** (výchozí) | [Drátek 180247 ESP32-S3 N16R8](https://dratek.cz/arduino-platforma/180247-esp32-s3-n16r8-vyvojovy-modul-s-wifi-a-ble-5.0-nespajeny-s-pinovou-listou-v-baleni.html) | 16 MB | [USB-C s i-tec](#quansheng-uv-k1--zapojení-usb-c--usb-c-wiring) nebo vlastní zásuvka USB-A |
| devkit | ESP32-S3 DevKitC-1 | 8 MB | Vlastní zásuvka USB-A |
| otg | Espressif ESP32-S3-USB-OTG | 8 MB | Vestavěná zásuvka s řízením napájení |

Profil dratek zapíná Octal PSRAM s možností běhu bez ní. Tabulka oddílů používá pouze část flash. Profil otg mění úrovně na GPIO 12, 13, 17 a 18 a pro desku Drátek není určen.

### Alternativní zapojení zásuvky USB-A pro Drátek

| Kontakt zásuvky | Připojení |
| --- | --- |
| 1 VBUS | Stabilizovaných 5 V přes proudově omezený USB spínač |
| 2 D− | GPIO19 |
| 3 D+ | GPIO20 |
| 4 GND | Společná zem zdroje a ESP32-S3 |

Číslování zkontroluj podle výkresu konkrétní zásuvky. Pohled na pájecí kontakty může být zrcadlový. D+ a D− veď společně a krátce. VBUS nepřipojuj na GPIO. Pro samostatně napájený USB port spoj pouze země, nespojuj výstupy dvou zdrojů 5 V. Rádio může po připojení začít nabíjet baterii. Zkontroluj odběr a první test proveď s nabitou baterií.

Při použití přidané zásuvky nech nativní USB-C volné. Pro monitor a nahrávání použij USB-UART. Pokud modul nemá samostatný převodník, použij externí 3,3V UART s TX na GPIO44, RX na GPIO43 a společnou zemí. Přesné napájení VBUS vestavěného USB-C u tohoto modulu není potvrzené.

## První přihlášení
1. Nahraj variantu pro svoji desku s alespoň 8 MB flash podle pokynů níže. Připoj sériový monitor na 115200 a stiskni RESET.
2. V řádku WiFi + Web KEY najdeš klíč o 16 znacích. Použij ho k připojení k síti OK5TVR-iGate a k přihlášení na http://192.168.4.1/ . Klíč zůstává stejný do vymazání NVS. Nesdílej celý log s klíčem.
3. Zadej SSID a heslo domácí Wi-Fi 2,4 GHz WPA2 (8 až 63 bajtů). Zpočátku nech odesílání vypnuté. Po uložení se ESP restartuje. Připoj se znovu přes přístupový bod nebo přes IP v domácí síti ze sériového monitoru. AP zůstává aktivní i při chybném hesle domácí sítě.
4. Spusť KISS TNC na UV-K1, připoj ho a stiskni 2. Na webu čekej TEST PASS. Pak zkontroluj skutečný příjem na 144,800 MHz.
5. Pro iGate nastav vlastní volací značku s volným SSID, platný APRS-IS passcode a povol odesílání. Výchozí server rotate.aprs2.net, TCP 14580. Po restartu ověř stav Ověřeno. Po ztrátě spojení následuje nový pokus po 30 sekundách.
6. Web používá HTTP a APRS-IS běžný TCP bez šifrování. Používej důvěryhodnou síť a nezpřístupňuj web do internetu. Nastavení se ukládá do NVS bez šifrování. Před předáním desky vymaž flash. Při shodě podsítě domácí sítě s 192.168.4.0/24 může vzniknout konflikt routování.

## Provoz
Web obnovuje údaje každé 3 sekundy. Čítače jsou od startu, v paměti je 12 posledních událostí.
RX ukazuje lokálně vytvořený řádek qAO nebo qAR při zapnutém zpětném směru (bez značky s náhradním LOCAL). IS a Odesláno znamenají zápis do TCP, nikoli potvrzení serveru.
Neposílá se test klávesy 2, neplatná data, NOCALL, RFONLY, NOGATE, TCPIP, TCPXX, obecné dotazy ani zapouzdřené pakety třetích stran. Přijímá jen KISS port 0, UI 03/F0, max. 256 B informačního pole. Duplicitní pakety se stejným zdrojem, cílem a obsahem se potlačují 30 s (posledních 48). Při výpadku se pakety nearchivují. Počet neodeslaných roste jen při povoleném iGate.
Pravidla https://www.aprs-is.net/IGateDetails.aspx

## Zapojení a spuštění
Rozbal ZIP a ve VS Code s PlatformIO otevři adresář obsahující platformio.ini.
Vyber profil podle desky v PlatformIO / Project Tasks. Použij Build, Upload a Monitor.
Programuj a čti log přes samostatný USB-UART na 115200 Bd. Po otevření monitoru stiskni RESET.
První sestavení vyžaduje internet pro stažení ESP-IDF.

* **dratek s i-tec** – postupuj podle [schématu USB-C](docs/usb-c.svg) v úvodu. Po programování odpoj kabel USB-UART před připojením zdroje k PD.
* **devkit a dratek s externí zásuvkou USB-A** – USB-A zásuvka pin 1 chráněných 5 V,
  pin 2 D− GPIO19, pin 3 D+ GPIO20, pin 4 společná GND. Použij krátké vodiče.
  Nepropojuj dva zdroje 5 V. Nativní USB desky nech při použití externí zásuvky volné.
* otg pouze pro originální Espressif ESP32-S3-USB-OTG. Přepínač baterie OFF,
  napájení z USB_DEV (samčí USB-A, 5 V), konzole přes USB-UART, rádio do USB_HOST.
  Profil zapne přepínač dat a napájení portu. Limit výstupu 500 mA.
  https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-usb-otg/user_guide.html

Použij nabitou stanici. Pro USB-A použij datový kabel USB-A na USB-C, pro i-tec USB-C na USB-C. Při opakovaných restartech odpoj rádio
a prověř odběr při nabíjení a napětí VBUS. Nepřemosťuj proudovou ochranu.
Spusť KISS TNC, nalaď 144,800 MHz a připoj rádio po spuštění USB Host. Následující hlášky platí při použití sériového monitoru.
Po hlášení DTR ON, RTS OFF: ESP_OK stiskni na rádiu 2. Fusion v7.0.0 pošle test do USB bez RF.
Úspěch poznáš podle PASS: Fusion key 2 USB RX. Zdrojová značka může být NOCALL.
Odpoj datový kabel a připoj ho znovu. Po otevření další session a aktivaci DTR zopakuj test.
Příjem ze vzduchu zkus zvlášť na známém APRS paketu. Test USB nepotvrzuje funkci RF ani TX.

## Diagnostika
- OPEN: ESP_ERR_TIMEOUT bez připojené stanice je normální. Bez VID/PID ověř kabel, profil, napájení.
- VID/PID, IF a EP popisují připojené zařízení. Při jiném VID/PID port zůstane zavřený.
- CDC OPEN OK potvrzuje otevření portu. Při chybě DTR se port uzavře a otevření se opakuje.
- RX vypíše nejvýše 32 bajtů z každého bloku. bytes počítá všechny přijaté bajty.
- frames počítá neprázdné KISS rámce, data rámce s příkazem 0, errors chyby escapování a přetečení
  nad 1024 bajtů, tests přesné shody s rámcem klávesy 2. Sériová počítadla se po odpojení vynulují.
- Sériový monitor má 115200 Bd. Rychlost virtuálního USB portu se nenastavuje.
- Fusion 7.0.0 https://github.com/armel/uv-k1-k5v3-firmware-custom/tree/v7.0.0/App/apps/kisstnc
- Ovladač Espressif usb_host_cdc_acm 2.1.0 je přiložen v components včetně licence Apache 2.0.

## Předkompilované obrazy
Po úspěšném běhu [GitHub Actions](https://github.com/ok5tvr/esp32-kiss-TNC/actions/workflows/build.yml) stáhni artefakt OK5TVR-dratek a rozbal jej do bin/. V adresáři bin vyber jediný soubor podle desky. Jde o sloučený obraz včetně bootloaderu
a tabulky oddílů pro zápis od 0x0. Zápis přepíše dosavadní firmware a může přepsat uživatelská data.
Před zápisem si zazálohuj původní obsah. Použij UART port správné desky, COM7 je příklad.
Pro esptool 4.x a Drátek lze použít následující příkaz.
```
python -m esptool --chip esp32s3 --port COM7 write_flash 0x0 bin/dratek.bin
```
Pro originální USB-OTG nahraď název souboru za bin/otg.bin. Po zápisu stiskni RESET.

## Sestavení ze zdrojů

V terminálu ESP-IDF 5.4 s Bash použij podle desky jeden profil. Každý profil má vlastní sdkconfig a sestavovací adresář.

```bash
bash scripts/check.sh
bash scripts/build.sh dratek
bash scripts/build.sh devkit
bash scripts/build.sh otg
```

Alternativně ve VS Code s PlatformIO vyber prostředí dratek nebo použij příkazy níže.

```sh
pio run -e dratek
pio run -e dratek -t upload
pio device monitor -b 115200
```

Provoz na konkrétní desce s rádiem je třeba ověřit. Testy na PC kontrolují KISS, rozpoznání testovacího rámce, formát qAO, filtrování a odpovědi přihlašovacího protokolu. Veřejný repozitář neobsahuje konfiguraci stanice. Neukládej do něj hesla, passcode ani výpis flash.
