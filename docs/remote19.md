# 0.19 • Dálkové ovládání / Remote control

## Česky

Ve výchozím stavu je příjem příkazů vypnutý a nejsou povoleny žádné příkazy. Automatickou odpověď dostaneš jen při lokálně povoleném TX. Pro RF potřebuješ funkční TNC, pro internetovou cestu povolený iGate a ověřené spojení s APRS-IS. Obě cesty zapínáš zvlášť. Přímé odpovědi na RF nemají cestu WIDE. Přes APRS-IS odpovídá stanice do APRS-IS. Jiný iGate může zprávu přenést mezi sítěmi.

1. Nastav lokální oprávnění stanice, značku a TX. Na záložce **Ovládání** začni jen s RF, svou přesnou značkou včetně SSID a dotazem STATUS. Zadej až 5 značek oddělených čárkou. Veřejné dotazy nech vypnuté. Ulož oprávnění.
2. V soukromé síti stiskni **Vytvořit novou kartu**. Vytiskni A4 s čísly 01 až 100 nebo čtyři proužky do peněženky po 25 heslech. Každé heslo má osm číslic, včetně případných počátečních nul. Zkontroluj značku a ID karty. Po pěti minutách, opuštění záložky nebo skrytí hesel už kartu nevytiskneš. Pokud tisk selže, vygeneruj novou. Nová karta ihned zruší předchozí.
3. Pro první ověření povol jeden vratný příkaz. Pošli na přesnou značku stanice zprávu `DIGI OFF 1`. Stanice například odpoví `CONFIRM DIGI OFF 1 KEY 07`. Ověř celý příkaz, adresáta i číslo. Pouze pokud jsi příkaz sám právě poslal, odpověz ze stejné značky a stejným kanálem `AUTH 07 12345678`, kde číslice nahradíš heslem z řádku 07. Pro poslední řádek použij `AUTH 100` a osm číslic. Přeškrtni řádek už při výzvě.
4. Výsledek `OK 07 DIGI OFF 1` znamená přijetí příkazu. Po minutě se obnoví místní režim. U vysílání a restartu OK potvrzuje požadavek, nikoli jeho fyzické dokončení. Při ztrátě odpovědi ověř stav dotazem STATUS nebo na webu. Potvrzení na úrovni aplikace se liší od APRS ack.
5. Ztracenou kartu zneplatni na webu. **Obnovit místní režim** ruší dočasné režimy, čekající výzvu a dosud neprovedený restart. Neobnoví spotřebované kódy. Vypnutím RF i APRS-IS v této záložce ukončíš ovládání. Místní pozastavení TX v Servisu má přednost.

| Zpráva | Funkce |
|---|---|
| STATUS, UPTIME, VER, HELP | Stav, doba provozu, verze, seznam dotazů |
| STATS, DX, HEARD | RX, přímé RX a DIGI za max. 24 hodinových úseků od startu, nejdelší přímý příjem, posledních 5 zdrojů |
| TEMP, GPS | Teplota čipu a dostupné napájecí napětí, GPS fix a počet satelitů |
| DIGI OFF 30, DIGI ON | Pozastavit nebo obnovit místně povolené opakování |
| IGATE OFF 30, IGATE ON | Pozastavit nebo obnovit předávání paketů oběma směry. Spojení, vlastní telemetrie a ovládání zůstávají aktivní |
| DOWN OFF 30 | Pozastavit jen předávání APRS-IS → RF. Časovač je nezávislý na IGATE ON |
| MODE FILL, MODE WIDE | Omezit opakování na lokálně povolené WIDE1-1 nebo WIDE2-2 a WIDE2-1 do restartu nebo obnovení režimu |
| BEACON, TELEMETRY | Vyžádat polohu nebo vzorek přes nakonfigurované výstupy |
| USBRESET, REBOOT | Obnovení USB portu nebo restart ESP po 8 s. Blokováno při zkušebním startu OTA |

Čas po OFF je 1 až 180 minut, bez čísla 30. Časovače a změny režimu jsou v RAM a restart obnoví místní konfiguraci. Právě předaný paket už nelze odvolat. Každý příkaz musí být zvlášť povolen. Veřejné dotazy zpřístupní pouze zaškrtnuté informační dotazy, včetně případných údajů o slyšených stanicích. I správci potřebují heslo pro každou změnu nebo jednorázovou akci. Všichni správci sdílejí jednu kartu.

### Omezení a rizika

- APRS je veřejné. Značka, výzva, odpověď i potvrzení mohou být podvrženy nebo zachyceny. Heslo ztěžuje opakované použití, ale nezaručuje identitu protistrany ani ochranu proti aktivnímu přeposílání a rušení. Nikdy nereaguj na nevyžádanou výzvu. Pro kritický dohled použij nezávislý kanál a ponech místní možnost zastavení.
- Web používá HTTP a společný přístupový klíč. Nesdílej jej a nevystavuj web přímo internetu. Generuj kartu jen v izolované důvěryhodné síti. Chraň tiskovou frontu, PDF a fyzické kopie. NVS obsahuje solené ověřovací hodnoty a čítač. Osmimístný prostor je omezený, chraň zařízení a zálohy flash. Po obnově staré flash vždy vyměň kartu.
- Vydání spotřebuje řádek před odesláním, i při chybě dopravy nebo restartu. Jedna aktivní výzva, 120 s, tři nesprávná osmimístná hesla ke správnému číslu znamenají blokaci na 15 minut. Při restartu během blokace běží znovu celá lhůta. Bez NTP. Po chybě zápisu výzva neodejde.
- Nejvýše jedna výzva za minutu a pět za hodinu od startu, informační odpovědi s odstupem 10 s. Podvržené žádosti mohou i tak kartu vyčerpat. Historie drží posledních 24 událostí v RAM bez hesel, čas v sekundách od startu. Nejde o úplný audit. Nepoužívej vlastní webový odesílač stanice pro zadávání hesel.
- Obsah APRS zpráv nesmí obsahovat další komentář. Podporováno je běžné číslo zprávy za znakem levé složené závorky. Přijaté číslované příkazy mají samostatné potvrzení APRS ack. Ověř podmínky svého oprávnění před zapnutím.

## English

Remote control is off by default. Enable local TX, then open **Remote**, select RF and/or verified APRS-IS, enter up to five exact operator calls including SSIDs, tick allowed commands and save. Public queries apply only to selected information requests. Start with STATUS. Generate a single shared card on an isolated trusted network. Print 100 eight-digit codes on A4 or four wallet slips. Print within five minutes and before leaving the tab. Codes cannot be recovered. Generating a new card invalidates the old one. Revoke a lost card immediately.

Send e.g. `DIGI OFF 1` to the station. Check the entire reply `CONFIRM DIGI OFF 1 KEY 07` against your own request. Reply from the same callsign and channel with `AUTH 07 12345678`, substituting the actual eight digits including leading zeros. Never answer unsolicited challenges. A code is spent before the challenge is sent. OK indicates acceptance, not RF delivery. No protocol-level APRS ack. RF replies are direct. A lost response does not imply failure.

STATUS, STATS (up to 24 hourly bins since boot), TEMP, UPTIME, DX, HEARD, GPS, VER and HELP are queries. DIGI OFF, IGATE OFF and DOWN OFF take 1–180 minutes, default 30. DIGI ON and IGATE ON restore locally permitted forwarding. DOWN OFF is independent. Local telemetry and control stay connected. MODE FILL and MODE WIDE select locally allowed paths only. BEACON and TELEMETRY request one transmission or sample. USBRESET and REBOOT run after 8 s. Restore local mode or reboot clears volatile overrides. Local TX pause takes priority.

One challenge at a time, 120 seconds, three wrong PINs trigger a 15-minute lockout. Maximum five challenges per hour and one per minute since boot. Query replies are spaced by 10 seconds. Last 24 events are in RAM. Protect printed copies, spool files and flash backups. Regenerate after restoring flash. HTTP and APRS are unencrypted. OTP does not prevent spoofed challenges, live relay, denial of service or physical flash compromise. Keep an independent shutdown path.

## Diagnostika DX / DX diagnostics

V záložce Ovládání najdeš posledních 24 rozpoznaných příkazů v RAM od startu. Pošli samostatnou zprávu `DX` na přesnou značku včetně SSID. Pro RF zapni vysílání, ovládání přes RF a příkaz DX. Povol přesnou značku odesílatele včetně SSID. Mezi informačními dotazy všech stanic nech alespoň 10 s. Odpověď `DX NA` znamená, že chybí údaj o dosahu. Odpověď přes RF je přímá bez WIDE. Předání TNC nepotvrzuje příjem protistanicí. Tabulka nezobrazuje PIN a po restartu se vymaže. Zprávy pro jinou základní značku a pakety vyřazené před zpracováním příkazů se nezobrazí.

Remote shows the last 24 recognized requests in RAM since boot. Send `DX` to the exact station SSID. Enable TX, RF control and DX, authorize the complete sender callsign and allow 10 s between queries across all senders. `DX NA` means no distance is available. RF replies are direct without WIDE. TNC handoff does not confirm delivery. PINs are omitted. Other base calls and packets rejected before command parsing are not listed.

## ID · ACK

ESP potvrzuje přijetí povoleného číslovaného požadavku stejným kanálem. Například na `DX{a1}34` pošle `acka1`. Potvrzení neznamená úspěch příkazu ani správnost PINu. Platí i při omezení četnosti odpovědí. Bez čísla se posílá pouze odpověď. RF je přímé. Ve sloupci ID · ACK značí TNC předání rádiu, IS TX zápis na server, RECENT potlačení rychlé kopie a pomlčka chybějící potvrzení. Pro nový dotaz použij nové číslo.

ESP remembers the latest 24 sender, channel and message ID combinations for up to 120 seconds in RAM. Retries repeat the ACK at most once per 3 seconds without running the request again. ACK indicates receipt only. Keep checking the actual command result. Unnumbered requests, incoming acknowledgements and unauthorized senders do not receive ACKs.
