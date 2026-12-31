# OK5TVR • USB KISS RX iGate 0.3

Příjmová brána z rádia do APRS-IS pro ESP32-S3 a Quansheng UV-K1(8) s aktivní aplikací KISS TNC.
ESP32-C5 nemá potřebný USB Host. Přenos pouze RF → APRS-IS, žádné vysílání do rádia.
Připojuj pouze testovanou stanici. Otevírá pouze 36B7:FFFF, rozhraní 0. VID/PID identifikuje typ zařízení, nikoli spuštěnou aplikaci.
Vypni ve stanici automatický beacon a DIGI, pokud chceš čistě poslechový test.

## Výběr desky

| Profil | Deska | Flash | USB Host |
| --- | --- | --- | --- |
| **dratek** (výchozí) | [Drátek 180247 ESP32-S3 N16R8](https://dratek.cz/arduino-platforma/180247-esp32-s3-n16r8-vyvojovy-modul-s-wifi-a-ble-5.0-nespajeny-s-pinovou-listou-v-baleni.html) | 16 MB | Vlastní zásuvka USB-A |
| devkit | ESP32-S3 DevKitC-1 | 8 MB | Vlastní zásuvka USB-A |
| otg | Espressif ESP32-S3-USB-OTG | 8 MB | Vestavěná zásuvka s řízením napájení |

Profil dratek využívá interní RAM a nevyžaduje aktivaci 8 MB PSRAM. Tabulka oddílů používá pouze část flash. Profil otg mění úrovně na GPIO 12, 13, 17 a 18 a pro desku Drátek není určen.

### Zapojení zásuvky USB-A pro Drátek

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
RX ukazuje lokálně vytvořený řádek qAO (bez značky s náhradním LOCAL). IS a Odesláno znamenají zápis do TCP, nikoli potvrzení serveru.
Neposílá se test klávesy 2, neplatná data, NOCALL, RFONLY, NOGATE, TCPIP, TCPXX, obecné dotazy ani zapouzdřené pakety třetích stran. Přijímá jen KISS port 0, UI 03/F0, max. 256 B informačního pole. Duplicitní pakety se stejným zdrojem, cílem a obsahem se potlačují 30 s (posledních 48). Při výpadku se pakety nearchivují. Počet neodeslaných roste jen při povoleném iGate.
Pravidla https://www.aprs-is.net/IGateDetails.aspx

## Zapojení a spuštění
Rozbal ZIP a ve VS Code s PlatformIO otevři adresář obsahující platformio.ini.
Vyber profil podle desky v PlatformIO / Project Tasks. Použij Build, Upload a Monitor.
Programuj a čti log přes samostatný USB-UART na 115200 Bd. Po otevření monitoru stiskni RESET.
První sestavení vyžaduje internet pro stažení ESP-IDF.

* devkit a dratek pro ESP32-S3 DevKitC-1. USB-A zásuvka pin 1 chráněných 5 V,
  pin 2 D− GPIO19, pin 3 D+ GPIO20, pin 4 společná GND. Použij krátké vodiče.
  Nepropojuj dva zdroje 5 V. Nativní USB desky nech při použití externí zásuvky volné.
* otg pouze pro originální Espressif ESP32-S3-USB-OTG. Přepínač baterie OFF,
  napájení z USB_DEV (samčí USB-A, 5 V), konzole přes USB-UART, rádio do USB_HOST.
  Profil zapne přepínač dat a napájení portu. Limit výstupu 500 mA.
  https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-usb-otg/user_guide.html

Použij nabitou stanici a datový kabel USB-A na USB-C. Při opakovaných restartech odpoj rádio
a prověř odběr při nabíjení a napětí VBUS. Nepřemosťuj proudovou ochranu.
Spusť KISS TNC, nalaď 144,800 MHz a připoj rádio až po hlášce Waiting for Quansheng.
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
