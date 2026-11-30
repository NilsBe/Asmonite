// Who is in the network? The board connects to the network it keeps (wlan set in the console), gets an address by
// DHCP, then asks by ARP for every address of its network (x.x.x.1 .. x.x.x.254 of a /24 network), one request every
// 15 ms, and lists each device that answers with its MAC. The same source for the ESP32, the ESP32-S3, the ESP32-C3,
// the ESP32-S31, the Pico W and the Pico 2 W: it has no line #pragma target, so Asmonite translates it for the board of
// Project > Target (the board in the tab Serial), and include "net.c" takes the small IP stack of cBelle and the
// WiFi of that board from cBelle\lib. Start it with F9.
//
// ARP (address resolution protocol) asks all of the network "who has 192.168.1.20? tell 192.168.1.73"; the device
// with this address answers with its MAC. Each device answers, even one that ignores pings, as long as it is awake (a
// phone that sleeps may not). A MAC whose first byte has the bit 0x02 set is "locally administered": not the one of
// the maker of the card but one the device made up, as phones and laptops do for each WiFi network.
#include "console.c"
#include "net.c"

enum { MAX_HOSTS = 254 };
int hosts_n = 0;
char hosts_ip[1016];  // 4 bytes each
char hosts_mac[1524];  // 6 bytes each
char scan_ip[4];

// the address ip is in the list
int known(char *ip) {
    for (int i = 0; i < hosts_n; i++) {
        if (same(hosts_ip + i * 4, ip, 4))
            return 1;
    }
    return 0;
}

// an answer that net_recv got: into the list, once for each address
void remember() {
    if (!arp_heard)
        return;
    arp_heard = 0;
    if (known(arp_heard_ip) || hosts_n >= MAX_HOSTS)
        return;
    copy(hosts_ip + hosts_n * 4, arp_heard_ip, 4);
    copy(hosts_mac + hosts_n * 6, arp_heard_mac, 6);
    hosts_n++;
}

// frames for ms milliseconds, the ARP answers among them into the list
void listen(int ms) {
    int t0 = wifi_millis();
    while (wifi_millis() - t0 < ms) {
        net_recv(5);
        remember();
    }
}

// one line: "192.168.1.1       02:00:00:12:34:56  router"
void show(char *ip, char *mac, char *what) {
    print_ip(ip);
    // the address in 18 places
    int w = 7;
    for (int i = 0; i < 4; i++) {
        if (ip[i] >= 10)
            w++;
        if (ip[i] >= 100)
            w++;
    }
    while (w < 18) {
        put_char(' ');
        w++;
    }
    print_mac(mac);
    print("  ");
    print(what);
    if (mac[0] & 2)
        print(" (locally administered MAC)");
    println("");
}

// one round: an ARP request to each address of the /24 network that has not answered yet
void ask_all() {
    for (int h = 1; h < 255; h++) {
        if (h == net_ip[3])
            continue;
        scan_ip[3] = h;
        if (!known(scan_ip)) {
            arp_send(1, scan_ip, zeros);
            listen(15);
        }
    }
}

void main() {
    println("ARP scan");
    net_init();
    print_network();
    int r = wifi_connect_saved();
    if (r != 0) {
        print("wifi_connect: error ");
        print_int(r);
        print(" (");
        print(wifi_error_text(r));
        println(")");
        return;
    }
    if (!dhcp_run()) {
        println("dhcp: no answer");
        return;
    }
    print("ip: ");
    print_ip(net_ip);
    print("  mask: ");
    print_ip(net_mask);
    println("");
    // the /24 network of our address (in a bigger network only this part of it)
    copy(scan_ip, net_ip, 3);
    print("asking ");
    scan_ip[3] = 1;
    print_ip(scan_ip);
    print(" .. ");
    scan_ip[3] = 254;
    print_ip(scan_ip);
    println(" ...");
    int t0 = wifi_millis();
    ask_all();
    listen(500);
    print_int(hosts_n);
    println(" answers; once more to the others ...");
    // a second round for the ones without an answer (an answer may get lost in the air, or among many at once)
    ask_all();
    // the late answers
    listen(2000);
    // the list in the order of the addresses
    for (int h = 1; h < 255; h++) {
        if (h == net_ip[3])
            show(net_ip, net_mac, "this board");
        for (int i = 0; i < hosts_n; i++) {
            char *p = hosts_ip + i * 4;
            if (p[3] == h && same(p, net_ip, 3)) {
                if (same(p, net_gw, 4))
                    show(p, hosts_mac + i * 6, "router");
                else
                    show(p, hosts_mac + i * 6, "");
            }
        }
    }
    print_int(hosts_n + 1);
    print(" devices, ");
    print_int((wifi_millis() - t0) / 1000);
    println(" s");
    wifi_done();
}
