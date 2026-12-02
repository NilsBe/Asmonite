// The address from the router: the board connects to the network it keeps (wlan set in the console) and asks for an
// address by DHCP; it shows what the router gave: the address and the mask of the network (and what follows from
// them: the address of the network, its broadcast address, how many devices fit into it), the router, the DNS server,
// the DHCP server and how long the address is lent (the lease), and the name the board told the router. The same
// source for the ESP32, the ESP32-S3, the ESP32-C3, the ESP32-S31, the Pico W and the Pico 2 W: Asmonite translates it
// for the board of Project > Target, include "net.c" takes the small IP stack of cBelle and the WiFi of that
// board from cBelle\lib. Start it with F9, or upload it and type "dhcp" in the console.
//
// DHCP in four UDP messages (dhcp_run of net.c), the board from port 68 to the server's port 67, to all
// (255.255.255.255: it has no address yet): DISCOVER ("who gives me an address?"), the OFFER of the server, REQUEST
// ("I take this one"), its ACK with the options (1 the mask, 3 the router, 6 the DNS server, 51 the lease, 54 the
// server). On the ESP32-C3 and the ESP32-S31 the WiFi service of the board does this itself in the background and
// renews the address; the program only takes it over (there is no lease and no server to show then).
#include "console.c"
#include "net.c"

char net_addr[4];  // the address of the network (the address AND the mask)
char bcast[4];  // its broadcast address (the address OR NOT the mask)

// the bits set in the mask (24 for 255.255.255.0)
int prefix_len() {
    int n = 0;
    for (int i = 0; i < 4; i++) {
        for (int b = 0; b < 8; b++) {
            if ((net_mask[i] >> (7 - b)) & 1)
                n++;
        }
    }
    return n;
}

// seconds as "86400 s (24 h 0 min)"
void print_duration(int s) {
    print_int(s);
    print(" s (");
    if (s >= 86400) {
        print_int(s / 86400);
        print(" d ");
    }
    print_int(s / 3600 % 24);
    print(" h ");
    print_int(s / 60 % 60);
    print(" min)");
}

// a line "label  address"
void show(char *label, char *ip) {
    print(label);
    print_ip(ip);
    println("");
}

void main() {
    println("DHCP");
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
    int t0 = wifi_millis();
    if (!dhcp_run()) {
        println("dhcp: no answer");
        return;
    }
    int t = wifi_millis() - t0;
    if (wifi_dhcp_by_service())
        print("the WiFi service of the board (on a PC: Windows) has the address (");
    else
        print("DISCOVER, OFFER, REQUEST, ACK (");
    print_int(t);
    println(" ms)");
    show("address:    ", net_ip);
    print("mask:       ");
    print_ip(net_mask);
    print(" (/");
    int p = prefix_len();
    print_int(p);
    println(")");
    for (int i = 0; i < 4; i++) {
        net_addr[i] = net_ip[i] & net_mask[i];
        bcast[i] = net_addr[i] | (~net_mask[i] & 0xFF);
    }
    show("network:    ", net_addr);
    show("broadcast:  ", bcast);
    if (p >= 8 && p <= 30) {
        print("devices:    up to ");
        print_int((1 << (32 - p)) - 2);
        println("");
    }
    show("router:     ", net_gw);
    show("dns server: ", net_dns);
    if (!wifi_dhcp_by_service()) {
        show("dhcp server:", net_server);
        print("lease:      ");
        print_duration(net_lease);
        println("");
    }
    print("name:       ");
    print(net_name);
    print(" (DHCP option 12; mDNS: ");
    print(net_name);
    println(".local)");
    wifi_done();
    println("dhcp end");
}
