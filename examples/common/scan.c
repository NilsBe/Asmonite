// The WiFi networks near the board: the program lets the WiFi of the board scan all channels and lists each network
// with its signal (dBm), its channel, how it is protected (open, WPA2, WPA3, ...), its BSSID (the MAC of the access
// point) and its name. The same source for the ESP32, the ESP32-S3, the ESP32-C3, the ESP32-S31, the Pico W and the
// Pico 2 W: it has no line #pragma target, so Asmonite translates it for the board of Project > Target (the board in
// the tab Serial), and include "wifi.c" takes the WiFi of that board from cBelle\lib. Start it with F9.
//
// The board needs its WiFi: the WiFi package on an ESP32 board, the files of the WiFi chip on a Pico W (Prepare Board
// in the Board Manager writes them; the first wifi_ call starts the WiFi). It needs no network: a scan only listens.
#include "console.c"
#include "wifi.c"

enum { NETS = 30 };
char nets[1440];  // NETS * WIFI_REC

// the protection of a network (WIFI_AUTH), 12 places
char *auth_name(int a) {
    if (a == 0)
        return "  open      ";
    if (a == 1)
        return "  WEP       ";
    if (a == 2)
        return "  WPA       ";
    if (a == 3)
        return "  WPA2      ";
    if (a == 4)
        return "  WPA/WPA2  ";
    if (a == 5)
        return "  WPA2-ENT  ";
    if (a == 6)
        return "  WPA3      ";
    if (a == 7)
        return "  WPA2/WPA3 ";
    return "  other     ";
}

// one network: "  -64 dBm  ch 11  WPA2        02:00:00:12:34:56  my-network"
void show(char *p) {
    int rssi = p[WIFI_RSSI];
    if (rssi >= 128)
        rssi -= 256;
    print("  ");
    print_int(rssi);
    print(" dBm  ch ");
    if (p[WIFI_CHANNEL] < 10)
        put_char(' ');
    print_int(p[WIFI_CHANNEL]);
    print(auth_name(p[WIFI_AUTH]));
    put_char(' ');
    print_mac(p + WIFI_BSSID);
    print("  ");
    if (p[WIFI_SSID] == 0)
        println("(hidden)");
    else
        println(p + WIFI_SSID);
}

// an error of the WiFi: its number and what it means
void show_error(char *what, int r) {
    if (r < 0)
        r = 0 - r;
    print(what);
    print(": error ");
    print_int(r);
    print(" (");
    print(wifi_error_text(r));
    println(")");
}

void main() {
    println("WiFi scan");
    int r = wifi_on();
    if (r != 0) {
        show_error("wifi_on", r);
        return;
    }
    int n = wifi_scan(nets, NETS);
    if (n < 0) {
        show_error("wifi_scan", n);
        return;
    }
    for (int i = 0; i < n; i++)
        show(nets + i * WIFI_REC);
    print_int(n);
    println(" networks");
    wifi_done();
}
