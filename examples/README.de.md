# Beispiele

Die Beispiele von Asmonite. Jedes hier ist noch einmal durchgesehen und auf den Boards getestet, für die es gedacht
ist; weitere folgen nach und nach. Sie sind in C (cBelle, der C-Compiler von Asmonite); von den Beispielen in
Assembler sind die ersten hier (siehe am Ende), die anderen kommen Board für Board.

`common/` enthält Programme, die auf jedem Board laufen (ESP32, ESP32-S3, ESP32-C3, ESP32-S31, Raspberry Pi Pico und
Pico 2, auch mit WLAN); Asmonite übersetzt sie für das Board, das du benutzt. Was sie mit `#include` einbinden
(`console.c`, `net.c`), ist die Bibliothek von cBelle ([`lib`](https://github.com/NilsBe/cbelle/tree/main/lib) in
seinem Repository): `lib/` für jedes Board, `lib/<board>/` für eines; in der ZIP-Datei liegt sie in `cBelle\lib`
neben Asmonite.exe. `<board>/` enthält Programme nur für ein Board, weil sie seine Hardware nutzen (Pins, Sensoren,
sein Display); `windows_intel/` die für Windows.

So startest du eines: Starten (F9) übersetzt es für das Board im Tab Serial und lässt es laufen; Argumente kommen in
Run > Parameters. Oder du lädst es im Board Manager hoch (oder mit Project > Compile and Upload) und tippst seinen
Namen in die Konsole des Boards, die Argumente nach dem Namen: `ping 192.168.1.20`, nicht `run ping 192.168.1.20`.

<!-- EXAMPLES_BEGIN: made from catalog.txt by tools/examples_build.py, change it there -->

## In C

Ein Quelltext für jedes Board: cBelle übersetzt ihn für das Board von Project > Target, Asmonite startet ihn dort
(F9), und der Debugger hält an einer Zeile des Quelltexts.

### Erste Schritte

- `common/hello.c`: **Hello, world.** Schreibt „Hello, world!“ über die serielle Ausgabe des Boards.
- `common/blink.c`: **Blinken.** Lässt die LED des Boards blinken; vorher oben `LED_PIN` für dein Board setzen.
- `common/runs.c`: **Eine Zahl, die bleibt.** Zählt, wie oft es gelaufen ist, in der Datei `runs.txt` auf dem Board
  (`file_size`, `file_read`, `file_write`); die Zahl bleibt auch ohne Strom. `cat runs.txt` in der Konsole zeigt sie,
  `rm runs.txt` fängt neu an.
- `common/args.c`: **Die Argumente eines Programms.** Zeigt die Argumente, die das Programm bekommt: den Text hinter
  seinem Namen in der Konsole (`args eins zwei`) oder beim Starten (F9) den Text aus *Run > Parameters*, ganz und
  Wort für Wort.

### Das Netz, von unten nach oben

Für die Boards mit WLAN. Außer `scan` brauchen sie ein Netz: einmal `wlan set` in der Konsole. Unter Windows (Ziel
Windows) nehmen sie das Netz des PCs, `scan` seinen WLAN-Adapter.

- `common/scan.c`: **WLAN-Netze in der Nähe.** Signal, Kanal, Schutz, BSSID und Name jedes Netzes, das das Board
  hört; ein Scan hört nur zu und braucht kein Netz.
- `common/arpscan.c`: **Wer ist im Netz?** Fragt jede Adresse seines /24-Netzes per ARP und listet die Geräte, die
  antworten, mit ihrer MAC.
- `common/ping.c`: **Ping.** Pingt den Router und einen Server im Internet (je vier Echo-Anfragen, ICMP) und zeigt
  die Zeiten wie der Ping eines PCs; mit einem Argument (`ping 192.168.1.20` oder `ping example.com`) diesen Host.
- `common/pingled.c`: **Die LED blitzt bei jedem Ping.** Das Board beantwortet die Pings, und seine LED blitzt bei
  jedem auf; die Adresse, die es zeigt, vom PC oder Handy aus pingen. Vorher oben `LED_PIN` für dein Board setzen.
- `common/wol.c`: **Wake-on-LAN.** Schickt das Magic Packet (ein UDP-Broadcast), das einen PC aus dem Schlaf oder aus
  dem ausgeschalteten Zustand startet (oben in `pc_mac()` die MAC des PCs setzen, oder `wol 02:00:00:12:34:56`); mit
  der Adresse des PCs nach der MAC wartet es danach, bis der PC auf einen Ping antwortet. Board und PC müssen im
  selben Netz sein.
- `common/udpecho.c`: **UDP-Echo.** Schickt jedes UDP-Paket an Port 7777 unverändert an den Absender zurück und zeigt
  es an; vom PC aus mit einer Zeile Python oder PowerShell (oben in der Datei). Board und PC müssen im selben Netz
  sein.
- `common/dhcp.c`: **Die Adresse vom Router (DHCP).** Holt eine Adresse per DHCP und zeigt, was der Router mitgibt:
  Adresse, Maske, Netz- und Broadcast-Adresse, wie viele Geräte ins Netz passen, Router, DNS- und DHCP-Server,
  Lease-Zeit und den Namen des Boards.
- `common/dns.c`: **Namen in Adressen (DNS).** Fragt den DNS-Server des Routers nach den Adressen einiger Namen und
  zeigt jede mit der Zeit der Antwort, dann noch einmal (aus seinem Cache, schneller); `dns asmonite.com` in der
  Konsole fragt nur diesen Namen.
- `common/ntp.c`: **Die Uhrzeit aus dem Netz (NTP).** Fragt den Zeitserver der PTB (oder `ntp pool.ntp.org` einen
  anderen) und zeigt Datum und Uhrzeit in UTC und in MEZ bzw. MESZ (die Sommerzeit nach der Regel der EU) und wie
  lange die Antwort brauchte.
- `common/webserver.c`, `common/index.html`: **Ein Webserver für die Dateien des Boards.** Liefert die Dateien des
  Boards an den Browser: `http://<adresse>/` gibt `index.html` (daneben eine kleine zum Hochladen), `/hello.txt` die
  Datei hello.txt; der Typ kommt aus der Endung (html, txt, css, js, png, jpg ...), ein unbekannter Name gibt 404.
  Auch unter `http://<name>.local/` (mDNS). Große Dateien kommen langsam (etwa 14 KB/s).
- `esp32/telnetd.c`, `esp32s3/telnetd.c`, `pico/telnetd.c`, `pico2/telnetd.c`: **Eine kleine Shell über das Netz
  (telnet).** Wartet auf Port 23 auf einen Telnet-Client (`telnet esp32.local` oder PuTTY mit Telnet) und hat Befehle
  für die Dateien (`ls`, `cat`, `hex`, `df`), den Speicher (`mem`), das Netz (`ip`, `ping`, `dns`), die LED (beim S3
  die RGB-LED: `led 0 0 32`), `uptime` und `reset`; mit `passwd set` in der Konsole fragt es nach dem Passwort, mit
  `boot telnetd` startet es nach jedem Reset.
- `common/httpget.c`: **Eine Webseite holen.** Über TCP, wie ein Browser sie anfragt: die Statuszeile und die
  Kopfzeilen der Antwort, der Titel der Seite, ihre Bytes und die Zeit (`httpget` fragt example.com, `httpget
  neverssl.com/` oder `httpget http://192.168.1.20:8080/status` eine andere Adresse); nur http.
- `common/httpsget.c`: **Eine Webseite über HTTPS.** Wie `httpget`, aber verschlüsselt, mit dem TLS 1.3 der
  C-Bibliothek (`tls.c`) (ChaCha20-Poly1305, X25519; der Handshake dauert auf einem ESP32 etwa 2 s): `httpsget` fragt
  example.com, `httpsget www.wikipedia.org/` einen anderen Server. Das Zertifikat des Servers wird noch nicht
  geprüft: verschlüsselt, aber nicht sicher gegen jemanden, der sich als der Server ausgibt. Noch nicht auf dem
  ESP32-C3 (zu groß für seinen RAM).

### Takt und Tempo

Wie schnell das Board rechnet, und der Takt seines Kerns, von einem Programm gesetzt. Was dahintersteckt: [Den Takt
des Kerns ändern](../docs/de/takt.md).

- `common/bench.c`: **Wie schnell ist das Board?** Vier kleine Aufgaben (das Sieb des Eratosthenes, CRC-32,
  Divisionen, Aufrufe einer Funktion), auf jedem Board dieselbe Arbeit, mit der Zeit für jede und der Summe; es läuft
  auch unter Windows, als Maßstab.
- `esp32/clockspeed.c`, `esp32s3/clockspeed.c`, `esp32c3/clockspeed.c`, `esp32s31/clockspeed.c`, `pico/clockspeed.c`,
  `pico2/clockspeed.c`: **Dieselbe Arbeit bei jedem Takt.** Misst die Zeit einer Schleife bei jedem Takt des Kerns;
  `cpu_clock` aus `cpuclock.c` setzt den Takt (ESP32 1 bis 240 MHz, ESP32-S3 10 bis 240 MHz, ESP32-C3 10 bis 160 MHz,
  ESP32-S31 1 bis 320 MHz, Pico 48 bis 133 MHz, Pico 2 48 bis 150 MHz). Am Ende stellt es den Takt wieder ein, den es
  vorgefunden hat.
- `esp32/slowclock.c`, `pico/slowclock.c`, `pico2/slowclock.c`: **Blinken bei wenigen kHz.** Die LED blinkt einmal je
  Sekunde, auch wenn `cpu_clock_khz` den Kern auf etwa 5 kHz (ESP32) oder 1 kHz (Pico, Pico 2) bringt; das Programm
  zählt dafür Takte statt Millisekunden. Auf dem ESP32 vorher `wlan off`.
- `esp32/setclock.c`, `esp32s3/setclock.c`, `esp32c3/setclock.c`, `esp32s31/setclock.c`, `pico/setclock.c`,
  `pico2/setclock.c`: **Den Takt der Konsole setzen.** Der Takt gilt dann für die Konsole und jedes Programm danach,
  bis zum Reset: hochladen, dann `setclock 240` (ESP32, ESP32-S3), `setclock 160` (ESP32-C3), `setclock 320`
  (ESP32-S31), `setclock 133` (Pico) oder `setclock 150` (Pico 2) in der Konsole; `setclock` allein zeigt den Takt,
  `info` und der Board Manager zeigen ihn auch.

### Für ein Board

Programme für ein Board, weil sie seine Hardware nutzen: Pins, Sensoren, sein Display.

- `esp32/bme280.c`: **Der Sensor BME280.** Temperatur, Luftdruck und Luftfeuchte eines Sensors BME280 (oder BMP280,
  ohne Feuchte) am I2C-Bus, alle zwei Sekunden (SDA an GPIO 21, SCL an GPIO 22; I2C von Hand über die Pins); `bme280
  5` in der Konsole misst fünfmal.
- `esp32/bme280_sleep.c`: **Messen im Light Sleep.** Dieselben Messungen alle zehn Sekunden, dazwischen der ESP32 im
  Light Sleep (wach etwa 10 ms der zehn Sekunden; der RTC-Timer weckt ihn, eine Taste beendet es). Es schaltet vorher
  das WLAN ab: Das übersteht den Schlaf nicht.
- `esp32/bme280_deep.c`: **Messen im Deep Sleep.** Eine Messung, dann eine Minute Deep Sleep, immer wieder; der Chip
  ist pro Messung etwa 150 ms wach, was es sich merken muss (Anzahl, Zeit, tiefste und höchste Temperatur), liegt im
  langsamen Speicher der RTC. Vorher hochladen und als Autostart-Programm setzen (`boot bme280_deep`); zum Beenden
  BOOT gedrückt halten (oder den COM-Port neu öffnen, oder EN und dann eine Taste), danach `noboot`.
- `esp32/tdisplay.c`: **Das Display des T-Display.** Das Farbdisplay des LilyGO TTGO T-Display (ST7789V, 240 x 135):
  Farbbalken, „Hello, world!“ in einer 5x7-Schrift (ein- bis dreifach vergrößert), die beiden Tasten (GPIO 0 und 35)
  mit ihren Zählern; SPI von Hand über die Pins.
- `esp32/tdisplay_spi.c`: **Das Display über SPI.** Dasselbe Bild über VSPI, die SPI-Einheit des ESP32, mit 40 MHz:
  das ganze Bild in 14 ms statt 350 ms von Hand.
- `pico/lcd28.c`: **Das Display Pico-ResTouch-LCD-2.8.** Das Farbdisplay von Waveshare zum Aufstecken (ST7789VW, 320
  x 240) über SPI1, die SPI-Einheit des RP2040, mit 24 MHz: Farbbalken, „Hello, world!“ in einer 5x7-Schrift, die
  Sekunden seit dem Start; das ganze Bild in 56 ms (bei 133 MHz, bei 48 MHz 127 ms).
- `pico/touch28.c`: **Malen auf dem Touch-Display.** Der Touchscreen (XPT2046) desselben Displays am selben SPI1:
  erst drei Kreuze antippen (die Kalibrierung), dann mit Finger oder Stift malen, oben die Farbe wählen; Messungen
  bei zu wenig Druck oder zu großer Streuung zählen nicht, so springen keine Punkte daneben.
- `esp32s31/rgbblink.c`: **Die RGB-LED.** Lässt die RGB-LED des ESP32-S31-Boards (eine WS2812 an GPIO 60) über
  `rgb()` seiner Konsole blinken; oben `COLOUR` für die Farbe setzen.
- `esp32s3/rgb.c`: **Die RGB-LED über den RMT.** Lässt die RGB-LED des ESP32-S3-Boards (eine WS2812 an GPIO 48, wie
  beim DevKitC) rot, grün und blau leuchten und durch den Farbkreis laufen, drei Runden; die kurzen Impulse der
  WS2812 sendet der RMT des Chips, gezählt im Takt des Quarzes. Ein Board mit seiner WS2812 an einem anderen Pin:
  oben `RGB_PIN` setzen.

### Für Windows

Asmonite übersetzt die Datei mit cBelle zu einem Programm für Windows (x86) und startet es im Debugger (F9); F8 geht
von Zeile zu Zeile.

- `windows_intel/hello.c`: **Hello, world für Windows.** Schreibt „Hello, world!“ in das Konsolenfenster.
- `windows_intel/printf.c`: **printf aus der C-Laufzeit.** `printf` aus `msvcrt.dll`, der C-Laufzeit von Windows:
  Zahlen, Hex, Zeichen und Texte im Format.
- `windows_intel/factorials.c`: **Fakultäten.** 1! bis 10! mit einer Funktion, die sich selbst aufruft, und wie man
  eine Zahl Ziffer für Ziffer ausgibt.
- `windows_intel/fizzbuzz.c`: **FizzBuzz.** 1 bis 20, Fizz bei Vielfachen von 3, Buzz bei Vielfachen von 5, FizzBuzz
  bei beiden: `if`, `else if`, `else`.
- `windows_intel/primes.c`: **Primzahlen.** Die Primzahlen unter 100 mit dem Sieb des Eratosthenes, in einem Array.
- `windows_intel/strings.c`: **Mit Text arbeiten.** Ein `char *` läuft durch einen Text, ein Array nimmt einen neuen
  auf (rückwärts, in Großbuchstaben).
- `windows_intel/table.c`: **Das Einmaleins.** Zwei `for`-Schleifen ineinander, die Zahlen rechtsbündig.
- `windows_intel/window.c`: **Ein Fenster.** Ein Programm mit Fenster: Menü (File > Exit), Eingabezeile, Knopf und
  Label; „Show“ kopiert den Text ins Label. Windows ruft die Fensterprozedur auf (`__stdcall`), `#pragma subsystem
  windows` startet es ohne Konsole. Für jedes Windows-Ziel (*Project > Target*), unter x64 und ARM64 mit den Feldern
  von 8 Bytes in `WNDCLASS`.
- `windows_intel/draw.c`: **Zeichnen mit der Maus.** Ein Fensterprogramm im üblichen Stil von C mit `<windows.h>`:
  `WinMain`, `LRESULT CALLBACK WndProc`, Menü mit Häkchen. Die linke Maustaste zeichnet, die rechte (oder *Color*)
  wechselt die Farbe, Esc löscht; `WM_PAINT` zeichnet das Bild aus der Liste der Punkte neu. Für jedes Windows-Ziel
  (*Project > Target*).
- `windows_intel/wol.c`: **Wake-on-LAN vom PC.** Weckt einen anderen PC mit dem „Magic Packet“ (UDP-Broadcast an Port
  9) über jedes Netz des PCs; die MAC aus *Run > Parameters* oder oben in `pc_mac()`, mit einer Adresse dahinter
  pingt es den PC, bis er antwortet.

## In Assembler

Assemblieren (Strg+F9) macht aus einer Datei das Programm daneben; Asmonite startet es im Debugger (F9), F5 setzt
einen Breakpoint, F8 und F7 gehen Schritt für Schritt.

### Auf den Boards

- `esp32/instructions_xtensa.asm`: **Die wichtigen Befehle, Schritt für Schritt.** Die wichtigen Befehle des
  Xtensa-Kerns nacheinander, jeder mit einem Kommentar, was er tut und welcher Wert herauskommt: Werte laden,
  rechnen, Bits, Speicher und Stack, bedingte Sprünge, Schleifen (auch `loop`), Unterprogramme mit `call0`, `call8`
  und `callx8` und eine Fakultät, die sich selbst aufruft. Ohne Pin: mit F7 Schritt für Schritt durchgehen und die
  Register verfolgen; am Ende zeigt das Ausgabefenster 120.
- `pico2/instructions_arm.asm`: **Die wichtigen Befehle des Arm-Kerns, Schritt für Schritt.** Die wichtigen Befehle
  des Cortex-M33 (Thumb-2) nacheinander, jeder mit einem Kommentar, was er tut, welcher Wert herauskommt und welche
  Flags (N Z C V) er setzt: Werte laden (`movw`/`movt`), rechnen (auch `udiv`, `mls`), Bits, Speicher und Stack,
  bedingte Sprünge (auch `cbz`, `tst`), IT-Blöcke, eine Schleife, Unterprogramme mit `bl`, `bx lr` und `blx` und eine
  Fakultät, die sich selbst aufruft. Ohne Pin: mit F7 über das USB-Kabel Schritt für Schritt durchgehen; am Ende
  kehrt es zur Konsole zurück, „Program ended (code 120)“.
- `pico/instructions_arm.asm`: **Die wichtigen Befehle des Cortex-M0+, Schritt für Schritt.** Die wichtigen Befehle
  des Pico (Thumb-1) nacheinander, jeder mit einem Kommentar, was er tut, welcher Wert herauskommt und welche Flags
  er setzt; dazu, wie man ohne die Befehle des Pico 2 auskommt: große Konstanten aus einem Wort hinter dem Code, die
  Division als Unterprogramm, Sprünge statt IT-Blöcken. Ohne Pin: mit F7 über das USB-Kabel Schritt für Schritt
  durchgehen; am Ende „Program ended (code 120)“.
- `esp32c3/instructions_riscv.asm`: **Die wichtigen Befehle von RISC-V, Schritt für Schritt.** Die wichtigen Befehle
  des ESP32-C3 (RV32IMC) nacheinander, jeder mit einem Kommentar, was er tut und welcher Wert herauskommt: Werte
  laden (`li`, `lui`, `auipc`), rechnen (auch `div`, `rem`), Bits und Vergleiche ohne Flags (`slt`, `sltu`), Speicher
  und Stack, Sprünge, die selbst vergleichen, eine Schleife, Unterprogramme mit `call`, `jal` und `jalr` und eine
  Fakultät, die `ra` auf dem Stack sichert. Ohne Pin: mit F7 über das USB-Kabel Schritt für Schritt; am Ende wartet
  es, Debug > Pause zeigt a0 = 120.

### Für Windows (x86)

- `windows_intel/demo.asm`: **Von 1 bis 5 zählen.** Zählt von 1 bis 5 und schreibt eine Zeile je Zahl (i386, ein
  Konsolenprogramm für Windows, `printf` aus `msvcrt.dll`).

### Für Windows on ARM

- `windows_arm/hello_arm32.asm`: **Hello, World auf Windows on ARM.** „Hello, World!“ für Windows on ARM (Thumb-2,
  PE, Machine ARMNT); Dismonite debuggt es auf einem Windows-on-ARM-Rechner (der Debug-Server `asmodbg`, siehe die
  README der ZIP-Datei).
- `windows_arm/hello_arm64.asm`: **Hello, World auf Windows on ARM, 64 Bit.** „Hello, World!“ für Windows on ARM in
  64 Bit (ARM64, PE32+, `printf` aus `msvcrt.dll`); Dismonite debuggt es auf einem Windows-on-ARM-Rechner (der
  Debug-Server `asmodbg64`, siehe die README der ZIP-Datei).
- `windows_arm/messagebox_arm32.asm`: **Ein Meldungsfenster auf Windows on ARM, 32 Bit.** Dasselbe wie
  `messagebox_arm64` in Thumb-2 (`.format pe gui`, PE32, ARMNT): `MessageBoxA` aus `user32.dll` mit den Argumenten in
  `r0` bis `r3`, die Adresse der Funktion mit `ldr` aus der Import-Tabelle; nach OK endet es mit `ExitProcess`.
- `windows_arm/messagebox_arm64.asm`: **Ein Meldungsfenster auf Windows on ARM, 64 Bit.** Ein Fensterprogramm für
  Windows on ARM in 64 Bit (`.format pe gui`, ARM64, PE32+): `MessageBoxA` aus `user32.dll` zeigt „Hello from a
  message box!“, die Argumente in `x0` bis `x3`; nach OK endet es mit `ExitProcess`. Das Fenster erscheint auf dem
  Desktop des Rechners, auf dem das Programm läuft.
- `windows_arm/if_arm32.asm`: **if, else und endif auf Windows on ARM, 32 Bit.** Dasselbe wie `if_arm64` in Thumb-2
  (ARMNT): asmoc macht aus jedem `if` einen Vergleich und einen bedingten Sprung (`bne`, `bge`, `bls`, `tst` und
  `beq`); jeder Block, der läuft, schreibt eine Zeile mit `printf`, die Summe 31 ist der Exit-Code. Die Werte liegen
  in `r4` bis `r7`, die `printf` nicht ändert.
- `windows_arm/if_arm64.asm`: **if, else und endif auf Windows on ARM, 64 Bit.** `if` / `else` / `endif` im Assembler
  (ARM64): asmoc macht aus jedem `if` einen Vergleich und einen bedingten Sprung (`==`, `signed <`, `unsigned >`, `&`
  wird `tst`). Jeder Block, der läuft, schreibt eine Zeile mit `printf` und zählt seine Zahl dazu; die Summe 31 ist
  auch der Exit-Code. Dasselbe Bitmuster `0xFFFFFFFF` ist ohne Vorzeichen die größte Zahl und mit Vorzeichen -1.

### Für DOS

- `dos/hello_exe.asm`: **Eine DOS-.EXE von Hand.** „Hello, World!“ als DOS-Programm (.EXE): der Kopf der Datei von
  Hand geschrieben und erklärt, und was eine .EXE von einer .COM unterscheidet; Asmonite startet es in QEMU mit
  FreeDOS (F9; vorher einmal `qemu\run_freedos.bat`).

<!-- EXAMPLES_END -->

Englisch: [README.md](README.md).
