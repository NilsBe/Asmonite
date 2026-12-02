// UDP echo: the board connects to the network it keeps (wlan set in the console), gets an address by DHCP and sends
// every UDP packet that comes to port 7777 back to its sender, as it came; it shows each one (its length, the sender,
// its first bytes as text). The same source for the ESP32, the ESP32-S3, the ESP32-C3, the ESP32-S31, the Pico W and
// the Pico 2 W: Asmonite translates it for the board of Project > Target, include "net.c" takes the small IP
// stack of cBelle and the WiFi of that board from cBelle\lib. Start it with F9, or upload it and type "udpecho" in the
// console; it runs until Ctrl+C (Stop in the tab Serial of Asmonite).
//
// From a PC in the same network (the board shows its address), with Python:
//   python -c "import socket; s=socket.socket(2,2); s.settimeout(2); s.sendto(b'hello',('192.168.1.20',7777)); print(s.recv(1500))"
// with the address of the board in place of 192.168.1.20; it prints b'hello'. Or in PowerShell:
//   $u = New-Object Net.Sockets.UdpClient; $u.Client.ReceiveTimeout = 2000; $u.Connect('192.168.1.20', 7777)
//   [void]$u.Send([Text.Encoding]::ASCII.GetBytes('hello'), 5); $e = $null; [Text.Encoding]::ASCII.GetString($u.Receive([ref]$e))
// A guest network mostly keeps its devices from one another: then no packet comes through.
#include "console.c"
#include "net.c"

enum {
    PORT = 7777,
    SHOW = 40  // the bytes of a packet shown as text
};
char peer[4];  // the sender of the packet
char text[44];  // its first bytes as text

// the packet of n bytes that came (rx + udp_off) back to its sender, and a line about it
void echo(int count, int n) {
    copy(peer, rx + udp_from, 4);
    int port = udp_sport;
    int k = n;
    if (k > SHOW)
        k = SHOW;
    copy(text, rx + udp_off, k);
    for (int i = 0; i < k; i++) {
        if (text[i] < 32 || text[i] > 126)
            text[i] = '.';
    }
    text[k] = 0;
    copy(udp_payload(), rx + udp_off, n);
    int r = udp_send(peer, PORT, port, n);
    print_int(count);
    print(": ");
    print_int(n);
    print(" bytes from ");
    print_ip(peer);
    put_char(':');
    print_int(port);
    print("  ");
    print(text);
    if (n > SHOW)
        print("...");
    if (r != 0) {
        print("  (sending it back: error ");
        print_int(r);
        put_char(')');
    }
    println("");
}

void main() {
    println("UDP echo");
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
    udp_listen(PORT);  // (on a PC the packets for the port come only after this)
    print("listening on ");
    print_ip(net_ip);
    put_char(':');
    print_int(PORT);
    println(" (Ctrl+C ends it)");
    int count = 0;
    while (1) {
        int n = net_recv(100);
        if (n > 0 && udp_dport == PORT) {
            count++;
            echo(count, n);
        }
    }
}
