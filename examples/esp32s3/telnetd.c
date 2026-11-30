// A small shell over the network: the board connects to the network it keeps (wlan set in the console), gets an
// address by DHCP and waits on TCP port 23 for a telnet client: "telnet <address>" or "telnet <name>.local" (Windows:
// the feature "Telnet Client", or PuTTY with the connection type Telnet). One client at a time; "help" lists the
// commands: the files of the board (ls, cat, hex, df), the memory (mem), the network (ip, ping, dns), the LED, uptime,
// a reset. With passwd set in the console it asks for the password (the third wrong one ends the connection). Start it
// with F9, or upload it and type "telnetd" in the console; with "boot telnetd" there it starts after every reset.
// Without the network or an address it tries again every 10 seconds (after a power cut the router may start slower
// than the board), also after a loss of the WiFi. It runs until Ctrl+C (Stop in the tab Serial of Asmonite).
// telnetd is a program for one board (its files, memory and LED are reached in the way of that chip): this one is for
// the ESP32-S3; examples/esp32, examples/esp32s3, examples/pico and examples/pico2 have one each.
//
// The ESP32-S3: the shell of examples/esp32/telnetd.c of the ESP32; its text goes to the USB port of the
// chip. What differs:
//   - the files: the flash from 2 MB to its end (the file system of the console) in the address space of the data,
//     through the cache, at 0x3C000000 + its place in the flash: the MMU of the S3 (one table at 0x600C5000 for both
//     caches and both cores, a word per page of 64 KB: the page of the flash) gets the pages 0x20 .. after the WiFi
//     has set the caches up (wifi_connect: the service maps its own pages 0x10 .. 0x14 the same way). Reading the
//     flash with the functions of the ROM while core 1 runs its code from the flash is not allowed.
//   - the LED: the board has an RGB LED WS2812 at GPIO 48 (as the console's rgb does it): 24 bits (green,
//     red, blue), a 1 high for about 0.7 us, a 0 for 0.35 us. The times come from a loop whose turns per millisecond
//     led measures against the timer of the service (wifi_millis) the first time.
//   - mem: the memory of the S3.
//
// Telnet: the bytes of a terminal over TCP. Commands of the protocol begin with the byte IAC (255): the server says
// WILL ECHO and WILL SUPPRESS-GO-AHEAD, so the client sends each key at once and shows only what comes back (the
// server echoes); other options the client offers are declined (DONT, WONT).
#pragma target esp32s3
#include "console.c"
#include "tcp.c"

enum {
    SH_PORT = 23,
    SH_FS_FLASH = 0x200000,  // the file system: its place in the flash
    SH_FS = 0x3C200000  // ... and in the address space of the data (0x3C000000 + its place)
};
int sh_fs_bytes = 0x200000;  // the file system: from 2 MB to the end of the flash (main sets it)
enum {
    SH_LINE = 120,
    SH_IAC = 255
};

char sh_obuf[1400];  // the output, sent as one segment
int sh_on = 0;
char sh_ibuf[256];  // the input of one tcp_recv
char sh_mbuf[256];  // the bytes mem shows (not sh_ibuf: the rest of the input is still in it)
char sh_line[124];  // the command line
int sh_len = 0;
char sh_argv[8];  // the words of the line: their places in sh_line
int sh_argc = 0;
int sh_iac = 0;  // telnet: 0 text, 1 after IAC, 2 the option of WILL ..., 3 inside SB
int sh_verb = 0;  // WILL, WONT, DO, DONT
int sh_cr = 0;  // the last byte was CR (its LF or 0 is no new line)
int sh_quit = 0;
int sh_login = 0;  // 1: the password is asked for (passwd set in the console), 0: in
int sh_tries = 0;  // the wrong passwords of this client
int sh_ok = 0;  // sh_number: it was a number
char sh_ip[4];
char sh_digits[12];
unsigned *sh_mem = (unsigned *)0;  // any word of the memory: sh_mem[address / 4]
unsigned *sh_mmu = (unsigned *)0x600C5000;  // the MMU of the flash cache: a word per page of 64 KB
// GPIO: OUT1_W1TS +0x14, OUT1_W1TC +0x18, ENABLE1_W1TS +0x30, FUNC48_OUT_SEL +0x614
unsigned *sh_gpio = (unsigned *)0x60004000;
unsigned *sh_pad48 = (unsigned *)0x600090C4;  // IO_MUX_GPIO48
unsigned *sh_rtc = (unsigned *)0x60008000;  // RTC_CNTL: OPTIONS0 bit 31 SW_SYS_RST
enum { SH_LED = 0x10000 };  // GPIO 48 in the registers of GPIO 32 .. 48
int sh_led_t0 = 0;  // the turns of the loop for a 0 (0.35 us) and a 1 (0.7 us); 0: not measured yet
int sh_led_t1 = 0;

// ---------- the output ----------

void sh_flush() {
    if (sh_on > 0)
        tcp_send(sh_obuf, sh_on);
    sh_on = 0;
}

void sh_put(int c) {
    if (sh_on == 1400)
        sh_flush();
    sh_obuf[sh_on] = c;
    sh_on++;
}

void sh_text(char *s) {
    int k = 0;
    while (s[k] != 0) {
        sh_put(s[k]);
        k++;
    }
}

void sh_nl() {
    sh_put(13);
    sh_put(10);
}

void sh_textln(char *s) {
    sh_text(s);
    sh_nl();
}

void sh_int(int v) {
    if (v < 0) {
        sh_put('-');
        v = 0 - v;
    }
    int k = 0;
    while (1) {
        sh_digits[k] = '0' + (int)((unsigned)v % 10);
        k++;
        v = (int)((unsigned)v / 10);
        if (v == 0)
            break;
    }
    while (k > 0) {
        k--;
        sh_put(sh_digits[k]);
    }
}

// a number in w places, right-aligned
void sh_int_w(int v, int w) {
    int k = 1;
    int t = v;
    while (t >= 10) {
        t = t / 10;
        k++;
    }
    while (k < w) {
        sh_put(' ');
        k++;
    }
    sh_int(v);
}

void sh_hexd(int d) {
    if (d < 10)
        sh_put('0' + d);
    else
        sh_put('a' + d - 10);
}

// v in hexadecimal, digits places
void sh_hex(int v, int digits) {
    int k = digits;
    while (k > 0) {
        k--;
        sh_hexd((v >> 4 * k) & 15);
    }
}

void sh_ipout(char *p) {
    for (int k = 0; k < 4; k++) {
        if (k > 0)
            sh_put('.');
        sh_int(p[k]);
    }
}

// ---------- the words of a line ----------

char *sh_arg(int k) {
    return sh_line + sh_argv[k];
}

void sh_split() {
    sh_argc = 0;
    int k = 0;
    while (k < sh_len && sh_argc < 8) {
        while (k < sh_len && sh_line[k] == ' ')
            k++;
        if (k >= sh_len)
            break;
        sh_argv[sh_argc] = k;
        sh_argc++;
        while (k < sh_len && sh_line[k] != ' ')
            k++;
        sh_line[k] = 0;
        k++;
    }
}

int sh_eq(char *a, char *b) {
    int k = 0;
    while (a[k] == b[k]) {
        if (a[k] == 0)
            return 1;
        k++;
    }
    return 0;
}

// a number: decimal, or hexadecimal with 0x; sh_ok says whether it was one
int sh_number(char *s) {
    int v = 0;
    int k = 0;
    sh_ok = s[0] != 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        k = 2;
        sh_ok = s[2] != 0;
        while (s[k] != 0) {
            int c = s[k];
            if (c >= '0' && c <= '9')
                v = v * 16 + c - '0';
            else if (c >= 'a' && c <= 'f')
                v = v * 16 + c - 'a' + 10;
            else if (c >= 'A' && c <= 'F')
                v = v * 16 + c - 'A' + 10;
            else
                sh_ok = 0;
            k++;
        }
        return v;
    }
    while (s[k] != 0) {
        if (s[k] < '0' || s[k] > '9')
            sh_ok = 0;
        v = v * 10 + s[k] - '0';
        k++;
    }
    return v;
}

// "192.168.178.1" into sh_ip; 1 or 0
int sh_dotted(char *s) {
    int k = 0;
    for (int part = 0; part < 4; part++) {
        if (s[k] < '0' || s[k] > '9')
            return 0;
        int v = 0;
        while (s[k] >= '0' && s[k] <= '9') {
            v = v * 10 + s[k] - '0';
            k++;
        }
        if (v > 255)
            return 0;
        sh_ip[part] = v;
        if (part < 3) {
            if (s[k] != '.')
                return 0;
            k++;
        }
    }
    return s[k] == 0;
}

// an address or a name (DNS) into sh_ip; 1 or 0
int sh_host(char *s) {
    if (sh_dotted(s))
        return 1;
    return dns_lookup(s, sh_ip);
}

// ---------- the files (through the cache) ----------

// the file system into the address space of the data: the pages of the flash from 2 MB to its end, each page at its
// own place (0x3C000000 + the place in the flash)
void sh_fs_map() {
    for (int k = 0; k < sh_fs_bytes / 0x10000; k++)
        sh_mmu[SH_FS_FLASH / 0x10000 + k] = (unsigned)(SH_FS_FLASH / 0x10000 + k);
}

int sh_le32(char *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
}

// a directory (0 or 1) valid: "AFS1", the CRC of its entries and of its word of boot
int sh_dir_ok(char *p) {
    if (sh_le32(p) != 0x31534641)
        return 0;
    unsigned c = wl_crc(0, p + 32, 2048);
    c = wl_crc(c, p + 12, 4);
    return (int)c == sh_le32(p + 8);
}

// the valid directory with the higher number (at +4), 0 when there is none
char *sh_dir() {
    char *d0 = (char *)SH_FS;
    char *d1 = (char *)(SH_FS + 4096);
    int ok0 = sh_dir_ok(d0);
    int ok1 = sh_dir_ok(d1);
    if (ok0 && ok1) {
        if ((unsigned)sh_le32(d1 + 4) > (unsigned)sh_le32(d0 + 4))
            return d1;
        return d0;
    }
    if (ok0)
        return d0;
    if (ok1)
        return d1;
    return (char *)0;
}

// the entry of the file s (32 bytes: the name, +20 its first sector, +24 its length), 0 when there is none
char *sh_find(char *d, char *s) {
    for (int k = 0; k < 64; k++) {
        char *e = d + 32 + 32 * k;
        if (e[0] != 0 && sh_eq(e, s))
            return e;
    }
    return (char *)0;
}

// where the bytes of the file of entry e are
char *sh_data(char *e) {
    return (char *)(SH_FS + sh_le32(e + 20) * 4096 - SH_FS_FLASH);
}

void cmd_ls() {
    char *d = sh_dir();
    if (d == (char *)0) {
        sh_textln("no file system (format in the console)");
        return;
    }
    int boot = sh_le32(d + 12);
    for (int k = 0; k < 64; k++) {
        char *e = d + 32 + 32 * k;
        if (e[0] != 0) {
            sh_text("  ");
            sh_text(e);
            int w = 0;
            while (e[w] != 0)
                w++;
            while (w < 20) {
                sh_put(' ');
                w++;
            }
            sh_int_w(sh_le32(e + 24), 8);
            if (boot == k + 1)
                sh_text("  starts after a reset");
            sh_nl();
        }
    }
}

void cmd_df() {
    char *d = sh_dir();
    if (d == (char *)0) {
        sh_textln("no file system");
        return;
    }
    int files = 0;
    int used = 0;
    for (int k = 0; k < 64; k++) {
        char *e = d + 32 + 32 * k;
        if (e[0] != 0) {
            files++;
            used += (sh_le32(e + 24) + 4095) / 4096 * 4096;
        }
    }
    sh_int(files);
    sh_text(" file(s), ");
    sh_int(used);
    sh_text(" bytes in use, ");
    sh_int(sh_fs_bytes - 8192 - used);
    sh_textln(" bytes free");
}

// the file of the first word, 0 (and why) when there is none
char *sh_file() {
    if (sh_argc < 2) {
        sh_textln("which file?");
        return (char *)0;
    }
    char *d = sh_dir();
    if (d == (char *)0) {
        sh_textln("no file system");
        return (char *)0;
    }
    char *e = sh_find(d, sh_arg(1));
    if (e == (char *)0)
        sh_textln("no such file");
    return e;
}

void cmd_cat() {
    char *e = sh_file();
    if (e == (char *)0)
        return;
    char *p = sh_data(e);
    int n = sh_le32(e + 24);
    for (int k = 0; k < n; k++) {
        int c = p[k];
        if (c == 10) {
            if (k == 0 || p[k - 1] != 13)
                sh_put(13);
            sh_put(10);
        } else if (c == 13 || c == 9 || (c >= 32 && c < 127)) {
            sh_put(c);
        } else {
            sh_put('.');
        }
    }
    if (n > 0 && p[n - 1] != 10)
        sh_nl();
}

// n bytes at p as lines of 16: the address (shown as addr), hex, text
void sh_dump(int addr, char *p, int n) {
    int k = 0;
    while (k < n) {
        sh_hex(addr + k, 8);
        sh_text("  ");
        int j = 0;
        for (j = 0; j < 16; j++) {
            if (k + j < n) {
                sh_hex(p[k + j], 2);
                sh_put(' ');
            } else {
                sh_text("   ");
            }
        }
        sh_put(' ');
        for (j = 0; j < 16; j++) {
            if (k + j < n) {
                int c = p[k + j];
                if (c >= 32 && c < 127)
                    sh_put(c);
                else
                    sh_put('.');
            }
        }
        sh_nl();
        k += 16;
    }
}

void cmd_hex() {
    char *e = sh_file();
    if (e == (char *)0)
        return;
    int n = sh_le32(e + 24);
    int off = 0;
    if (sh_argc >= 3)
        off = sh_number(sh_arg(2));
    if (off < 0 || off >= n) {
        sh_textln("the file is shorter");
        return;
    }
    int m = n - off;
    if (m > 256)
        m = 256;
    sh_dump(off, sh_data(e) + off, m);
}

// ---------- memory ----------

// a (up to a + n) lies in RAM or ROM that may be read: the ROM (and its constants), the RAM on the bus of the
// instructions and of the data, the RTC fast memory, the file system through the cache; not the registers of the
// devices (reading some of them changes something)
int sh_readable(int a, int n) {
    int e = a + n;
    if (a >= 0x40000000 && e <= 0x40060000)
        return 1;
    if (a >= 0x3FF00000 && e <= 0x3FF20000)
        return 1;
    if (a >= 0x40370000 && e <= 0x403E0000)
        return 1;
    if (a >= 0x3FC88000 && e <= 0x3FD00000)
        return 1;
    if (a >= 0x600FE000 && e <= 0x60100000)
        return 1;
    if (a >= SH_FS && e <= SH_FS + sh_fs_bytes)
        return 1;
    return 0;
}

void cmd_mem() {
    if (sh_argc < 2) {
        sh_textln("mem address [bytes]");
        return;
    }
    int a = sh_number(sh_arg(1)) & ~3;
    int n = 64;
    if (sh_argc >= 3)
        n = sh_number(sh_arg(2));
    if (n < 4)
        n = 4;
    if (n > 256)
        n = 256;
    n = (n + 3) & ~3;
    if (!sh_readable(a, n)) {
        sh_textln("not readable here: ROM 0x40000000.., IRAM 0x40370000.., DRAM 0x3FC88000..,");
        sh_textln("  RTC 0x600FE000.., files 0x3C200000..");
        return;
    }
    // word by word (the IRAM takes no byte loads) into sh_mbuf, then shown
    for (int k = 0; k < n / 4; k++) {
        unsigned w = sh_mem[(a + 4 * k) / 4];
        sh_mbuf[4 * k] = (int)w & 0xFF;
        sh_mbuf[4 * k + 1] = (int)(w >> 8) & 0xFF;
        sh_mbuf[4 * k + 2] = (int)(w >> 16) & 0xFF;
        sh_mbuf[4 * k + 3] = (int)(w >> 24) & 0xFF;
    }
    sh_dump(a, sh_mbuf, n);
}

// ---------- the network, the board ----------

void cmd_ip() {
    sh_text("ip ");
    sh_ipout(net_ip);
    sh_text("  mask ");
    sh_ipout(net_mask);
    sh_text("  router ");
    sh_ipout(net_gw);
    sh_text("  dns ");
    sh_ipout(net_dns);
    sh_nl();
    sh_text("mac ");
    for (int k = 0; k < 6; k++) {
        if (k > 0)
            sh_put(':');
        sh_hex(net_mac[k], 2);
    }
    sh_text("  client ");
    sh_ipout(tcp_ip);
    sh_nl();
}

void cmd_dns() {
    if (sh_argc < 2) {
        sh_textln("dns name");
        return;
    }
    if (dns_lookup(sh_arg(1), sh_ip)) {
        sh_text(sh_arg(1));
        sh_text(" = ");
        sh_ipout(sh_ip);
        sh_nl();
    } else {
        sh_textln("no address");
    }
}

// four pings, each line at once
void cmd_ping() {
    if (sh_argc < 2) {
        sh_textln("ping address-or-name");
        return;
    }
    if (!sh_host(sh_arg(1))) {
        sh_textln("no address for it");
        return;
    }
    int got = 0;
    for (int seq = 1; seq < 5; seq++) {
        ping_got = -1;
        int t0 = wifi_millis();
        if (ping_send(sh_ip, seq, 32) != 0) {
            sh_textln("no answer to ARP");
            return;
        }
        int t = 0;
        // tcp_poll: the frames of the WiFi and of the telnet connection both
        while (ping_got != seq && t < 2000) {
            tcp_poll(10);
            t = wifi_millis() - t0;
        }
        if (ping_got == seq) {
            sh_text("reply from ");
            sh_ipout(ping_from);
            sh_text(": seq ");
            sh_int(seq);
            sh_text(", ttl ");
            sh_int(ping_ttl);
            sh_text(", ");
            sh_int(t);
            sh_textln(" ms");
            got++;
        } else {
            sh_textln("no reply within 2 s");
        }
        sh_flush();
        while (wifi_millis() - t0 < 1000)
            tcp_poll(10);
    }
    sh_int(got);
    sh_textln(" of 4 replies");
}

// GPIO 48 an output (low), and the turns of the wait loop for a 0 and a 1 of the WS2812: 2000000 turns of the same
// loop, timed by the timer of the service
void sh_led_init() {
    sh_pad48[0] = 0x1800;  // MCU_SEL 1 (GPIO), FUN_DRV 2
    sh_gpio[0x614 / 4] = 0x100;  // GPIO_FUNC48_OUT_SEL_CFG: the bit of GPIO_OUT1
    sh_gpio[0x18 / 4] = SH_LED;  // low
    sh_gpio[0x30 / 4] = SH_LED;  // an output
    int t0 = wifi_millis();
    int n = 2000000;
    int j = 0;
    while (j < n)
        j++;
    int dt = wifi_millis() - t0;
    if (dt < 1)
        dt = 1;
    sh_led_t0 = 700 / dt;  // 0.35 us: 2000 turns per ms / dt, times 0.35
    sh_led_t1 = 1400 / dt;  // 0.7 us
    if (sh_led_t0 < 1)
        sh_led_t0 = 1;
    if (sh_led_t1 <= sh_led_t0)
        sh_led_t1 = sh_led_t0 + 1;
}

// the colour (green << 16 | red << 8 | blue) to the WS2812: 24 bits, the high one first, then low for 1 ms
void sh_led_send(int grb) {
    int n0 = sh_led_t0;
    int n1 = sh_led_t1;
    for (int k = 0; k < 24; k++) {
        int n = n0;
        if ((grb >> (23 - k)) & 1)
            n = n1;
        sh_gpio[0x14 / 4] = SH_LED;  // high
        int j = 0;
        while (j < n)
            j++;
        sh_gpio[0x18 / 4] = SH_LED;  // low
    }
    int t0 = wifi_millis();
    while (wifi_millis() - t0 < 2) { }
}

// led alone: the colour telnetd gave the LED last (the WS2812 cannot be read back: before the first switch telnetd
// does not know it); led on (white, not bright), led off, led toggle (off, or on in the colour before), led r g b
// (0 .. 255 each)
int sh_led_rgb = -1;  // (r << 16) | (g << 8) | b as telnetd sent it last; -1 not switched by telnetd yet
int sh_led_last = 0x101010;  // the last colour that was not off (toggle switches it on again)

void cmd_led() {
    int rgb = sh_led_rgb;
    if (sh_argc == 2 && sh_eq(sh_arg(1), "on")) {
        rgb = 0x101010;
    } else if (sh_argc == 2 && sh_eq(sh_arg(1), "off")) {
        rgb = 0;
    } else if (sh_argc == 2 && sh_eq(sh_arg(1), "toggle")) {
        if (sh_led_rgb > 0)
            rgb = 0;
        else
            rgb = sh_led_last;
    } else if (sh_argc == 4) {
        rgb = ((sh_number(sh_arg(1)) & 255) << 16) | ((sh_number(sh_arg(2)) & 255) << 8) | (sh_number(sh_arg(3)) & 255);
    } else if (sh_argc != 1) {
        sh_textln("led, led on, led off, led toggle, led r g b (0 .. 255 each)");
        return;
    }
    if (sh_argc > 1) {
        if (sh_led_t0 == 0)
            sh_led_init();
        int r = (rgb >> 16) & 255;
        int g = (rgb >> 8) & 255;
        int b = rgb & 255;
        sh_led_send((g << 16) | (r << 8) | b);
        sh_led_rgb = rgb;
        if (rgb > 0)
            sh_led_last = rgb;
    }
    if (sh_led_rgb < 0) {
        sh_textln("the LED: not switched by telnetd yet (led on, led off, led toggle, led r g b)");
    } else if (sh_led_rgb == 0) {
        sh_textln("the LED is off");
    } else {
        sh_text("the LED is on: ");
        sh_int((sh_led_rgb >> 16) & 255);
        sh_put(' ');
        sh_int((sh_led_rgb >> 8) & 255);
        sh_put(' ');
        sh_int(sh_led_rgb & 255);
        sh_textln(" (r g b)");
    }
}

void cmd_uptime() {
    int s = wifi_millis() / 1000;
    sh_int(s / 3600);
    sh_put(':');
    sh_put('0' + s / 600 % 6);
    sh_put('0' + s / 60 % 10);
    sh_put(':');
    sh_put('0' + s % 60 / 10);
    sh_put('0' + s % 10);
    sh_textln(" since the WiFi started");
}

void cmd_help() {
    sh_textln("  ls                  the files of the board");
    sh_textln("  cat name            a file as text");
    sh_textln("  hex name [offset]   256 bytes of a file");
    sh_textln("  df                  the room in the flash");
    sh_textln("  mem address [n]     n bytes of the memory (RAM, ROM)");
    sh_textln("  ip                  the addresses of the board");
    sh_textln("  ping host           four pings (an address or a name)");
    sh_textln("  dns name            the address of a name");
    sh_textln("  led [on|off|toggle|r g b]  the RGB LED at GPIO 48 (alone: its state)");
    sh_textln("  uptime              the time since the WiFi started");
    sh_textln("  reset               starts the board again (the console, or its autostart)");
    sh_textln("  quit                ends the connection");
}

void sh_prompt() {
    sh_text("esp32s3> ");
}

// a whole line: its command
void sh_command() {
    sh_split();
    if (sh_argc == 0)
        return;
    char *c = sh_arg(0);
    print("command: ");
    println(c);
    if (sh_eq(c, "help") || sh_eq(c, "?")) {
        cmd_help();
    } else if (sh_eq(c, "ls")) {
        cmd_ls();
    } else if (sh_eq(c, "cat")) {
        cmd_cat();
    } else if (sh_eq(c, "hex")) {
        cmd_hex();
    } else if (sh_eq(c, "df")) {
        cmd_df();
    } else if (sh_eq(c, "mem")) {
        cmd_mem();
    } else if (sh_eq(c, "ip")) {
        cmd_ip();
    } else if (sh_eq(c, "dns")) {
        cmd_dns();
    } else if (sh_eq(c, "ping")) {
        cmd_ping();
    } else if (sh_eq(c, "led")) {
        cmd_led();
    } else if (sh_eq(c, "uptime")) {
        cmd_uptime();
    } else if (sh_eq(c, "quit") || sh_eq(c, "exit")) {
        sh_textln("bye");
        sh_quit = 1;
    } else if (sh_eq(c, "reset")) {
        sh_textln("reset");
        sh_flush();
        tcp_close();
        sh_rtc[0] = sh_rtc[0] | 0x80000000;  // RTC_CNTL_SW_SYS_RST
    } else {
        sh_text(c);
        sh_textln(": no such command (help)");
    }
}

// telnet: the answer to WILL / DO x of the client (ECHO 1 and SUPPRESS-GO-AHEAD 3 are ours: their DO is fine)
void sh_option(int x) {
    if (sh_verb == 253 && x != 1 && x != 3) {
        sh_put(SH_IAC);
        sh_put(252);
        sh_put(x);
    } else if (sh_verb == 251) {
        sh_put(SH_IAC);
        sh_put(254);
        sh_put(x);
    }
}

// the welcome, after the password (or without one)
void sh_welcome() {
    sh_textln("telnetd on the ESP32-S3 (help: the commands)");
    if (!wifi_login_set())
        sh_textln("(no password: passwd set in the console of the board gives one)");
    sh_prompt();
}

// Enter while the password is asked for: the one of passwd set (about 2 s to check it)? In, else again; the third wrong
// one ends the session
void sh_check() {
    sh_line[sh_len] = 0;
    sh_flush();
    int ok = wifi_login_check(sh_line);
    for (int i = 0; i < SH_LINE; i++)
        sh_line[i] = 0;
    sh_len = 0;
    if (ok) {
        sh_login = 0;
        print("client logged in");
        println("");
        sh_welcome();
        return;
    }
    sh_tries++;
    print("client: a wrong password");
    println("");
    if (sh_tries >= 3) {
        sh_textln("wrong password, the third time: bye");
        sh_quit = 1;
        return;
    }
    sh_textln("wrong password");
    sh_text("password: ");
}

// one byte from the client
void sh_byte(int c) {
    if (sh_iac == 1) {
        if (c >= 251 && c <= 254) {
            sh_verb = c;
            sh_iac = 2;
        } else if (c == 250) {
            sh_iac = 3;  // SB ... IAC SE
        } else {
            sh_iac = 0;  // IAC IAC (a byte 255) or a command of one byte
        }
        return;
    }
    if (sh_iac == 2) {
        sh_option(c);
        sh_iac = 0;
        return;
    }
    if (sh_iac == 3) {
        if (c == SH_IAC)
            sh_iac = 4;
        return;
    }
    if (sh_iac == 4) {
        if (c == 240)
            sh_iac = 0;  // SE
        else
            sh_iac = 3;
        return;
    }
    if (c == SH_IAC) {
        sh_iac = 1;
        return;
    }
    if ((c == 10 || c == 0) && sh_cr) {
        sh_cr = 0;
        return;
    }
    sh_cr = c == 13;
    if (c == 13 || c == 10) {
        sh_nl();
        if (sh_login) {
            sh_check();
        } else {
            sh_command();
            sh_len = 0;
            if (!sh_quit)
                sh_prompt();
        }
    } else if (c == 8 || c == 127) {
        if (sh_len > 0) {
            sh_len--;
            if (!sh_login) {
                sh_put(8);
                sh_put(' ');
                sh_put(8);
            }
        }
    } else if (c == 3) {
        sh_textln("^C");
        sh_len = 0;
        if (sh_login)
            sh_text("password: ");
        else
            sh_prompt();
    } else if (c >= 32 && c < 127 && sh_len < SH_LINE) {
        sh_line[sh_len] = c;
        sh_len++;
        if (!sh_login)
            sh_put(c);  // the password: no echo
    }
}

// one client, until quit, its end, or 10 minutes without a key
void sh_session() {
    sh_on = 0;
    sh_len = 0;
    sh_iac = 0;
    sh_cr = 0;
    sh_quit = 0;
    sh_put(SH_IAC);
    sh_put(251);
    sh_put(1);  // WILL ECHO
    sh_put(SH_IAC);
    sh_put(251);
    sh_put(3);  // WILL SUPPRESS-GO-AHEAD
    sh_tries = 0;
    sh_login = wifi_login_set();
    if (sh_login)
        sh_text("password: ");
    else
        sh_welcome();
    sh_flush();
    int idle = wifi_millis();
    while (!sh_quit) {
        int k = tcp_recv(sh_ibuf, 256, 1000);
        if (k < 0)
            break;
        if (k == 0) {
            if ((wifi_status() & 1) == 0)
                break;  // the WiFi is gone: the client too
            if (wifi_millis() - idle > 600000) {
                sh_textln("");
                sh_textln("10 minutes without a key: bye");
                break;
            }
            continue;
        }
        idle = wifi_millis();
        for (int j = 0; j < k; j++)
            sh_byte(sh_ibuf[j]);
        sh_flush();
    }
    sh_flush();
}

// the network the board keeps and an address of DHCP: 1; 0 when the board keeps none (wlan set in the console) or the
// WiFi package is missing. Else it tries again every 10 seconds until it has both: after a power cut the router may
// start slower than the board, and after a loss of the WiFi the address may be another one
int sh_online() {
    while (1) {
        print_network();
        int r = wifi_connect_saved();
        if (r != 0) {
            print("wifi_connect: error ");
            print_int(r);
            print(" (");
            print(wifi_error_text(r));
            print(")");
            println("");
            if (r == WIFI_E_NONET || r == WIFI_E_FILES)
                return 0;
        } else if (dhcp_run()) {
            return 1;
        } else {
            println("dhcp: no answer");
        }
        println("again in 10 seconds");
        wifi_wait(10000);
    }
}

void main() {
    println("telnetd");
    // first the service out of the files (by the ROM, core 1 is not on yet) and the size of the flash; the files
    // through the cache once the service has set the caches up (wifi_connect)
    if (wifi_start() != 0) {
        println(wifi_error_text(WIFI_E_FILES));
        return;
    }
    sh_fs_bytes = wifi_flash_size() - SH_FS_FLASH;
    net_init();
    while (sh_online()) {
        sh_fs_map();
        mdns_start();
        print("telnet ");
        print_ip(net_ip);
        println("  (port 23)");
        print("or telnet ");
        print(net_name);
        println(".local");
        while ((wifi_status() & 1) != 0) {
            tcp_listen(SH_PORT);
            if (!tcp_accept(10000))
                continue;
            print("client ");
            print_ip(tcp_ip);
            println("");
            sh_session();
            tcp_close();
            println("client gone");
        }
        println("the WiFi is gone");
    }
    wifi_done();
    println("telnetd end");
}
