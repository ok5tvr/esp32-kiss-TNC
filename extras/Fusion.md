# KISS RSSI · Quansheng UV-K1 Fusion 7.0.0

Optional experimental app for the radio. Never flash an .app file as radio firmware or ESP firmware.
Modified by OK5TVR from Johan Denoyer F4WAT and Armel F4HWN, Apache-2.0.
[Original KISS TNC](https://github.com/armel/uv-k1-k5v3-firmware-custom/blob/f6f34cbc3e10dd688f8348cc7f4300a859064621/App/apps/kisstnc/kisstnc_app.c#L266-L283)
reads RSSI in accept() and uses it on the display. Its USB data frames carry AX.25 only.

Install through the compatible Fusion app loader. Keep the standard app for other clients.
With the radio disconnected from ESP, back up your settings. Select KISS RSSI in place of KISS TNC, then reconnect USB.
On ESP select Fusion. First test RX with RF TX off. Key 2 remains a synthetic test without RSSI.
A received packet via a repeater reports signal strength of the last RF hop.

Changes to the radio app: store RSSI in the free FCS space per queued frame.
After unescaping, the USB record is 06 52 magnitude length_low7 length_high7 followed by AX.25 without FCS.
Magnitude is minus dBm (1–160). The length lets ESP reject interrupted records.
The radio answers 06 52 3F with 06 52 21 for a host health check. These commands do not key the transmitter.
The receiver's raw reading at frame acceptance can differ from true calibrated signal strength.
TX and the key 2 test use the original protocol. Stock Fusion v7 still works without the new fields.

## Český postup

Soubor KISSRSSI.app je volitelná aplikace pro Fusion 7.0.0. Nepoužívej jej jako celý firmware ani pro OTA desky ESP.
Zálohuj nastavení a použij kompatibilní správce aplikací Fusion. Spusť KISS RSSI místo KISS TNC a znovu připoj USB.
Na ESP ponech profil Quansheng, nejprve nech vypnuté TX. V záložce Stanice ověř RSSI na skutečném příjmu.
Tlačítko 2 odesílá test bez RSSI. Při příjmu přes DIGI patří hodnota poslednímu vysílači na trase.
Pro jiné klienty KISS se vrať k původní aplikaci. Úprava je experimentální.
