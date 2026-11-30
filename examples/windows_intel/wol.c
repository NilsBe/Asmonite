// Wake-on-LAN from the PC: the "magic packet" for another PC to all of the network (a UDP broadcast to port 9),
// three times. A PC whose network card is set up for it starts from sleep or from off. The Windows version of
// examples\common\wol.c (that one runs on the boards with WiFi, through net.c of cBelle): the same steps and texts;
// the network here is the one of Windows: Winsock (ws2_32.dll) sends the broadcast, IcmpSendEcho (iphlpapi.dll) the
// pings.
//
// A PC has more than one network: the card or the WiFi, and often virtual ones (VirtualBox, WSL, a VPN). Windows
// sends a packet to 255.255.255.255 out of only one of them, and that may be a virtual one. So the packet goes to the
// broadcast address of each network of the PC (its address with all the bits of the host part 1, 192.168.1.255 in
// 192.168.1.0/24): Windows sends each one out of the card of that network. GetAdaptersInfo (iphlpapi.dll) tells the
// addresses and masks.
//
// "wol" wakes the PC of pc_mac() below (put the MAC of yours there), "wol 02:00:00:12:34:56" that MAC. With an
// address after it ("wol 02:00:00:12:34:56 192.168.1.20") it then pings the PC every two seconds and says when it
// answers, for two minutes at most.
//
// The magic packet: 6 bytes FF, then the MAC of the PC 16 times (102 bytes). The network card looks for this pattern
// in every frame it gets, whatever the protocol around it: UDP to port 9 ("discard") is only the usual way. The two
// PCs have to be in the same network: a broadcast does not go through a router.
//
// On the PC to wake: in the BIOS / UEFI "Wake on LAN" (or "Power on by PCI-E") on; in Windows in the device manager,
// the network card, Power Management: "Allow this device to wake the computer" and "Only allow a magic packet", and
// in Advanced "Wake on Magic Packet". Windows' fast startup ("Turn on fast startup" in the power options) keeps some
// cards from waking a PC that is off. A PC on WiFi mostly does not wake this way, one on a cable does.

#include "console.c"

#pragma import ws2_32.dll
int WSAStartup(int version, char *data);
unsigned socket(int family, int type, int protocol);
int setsockopt(unsigned s, int level, int name, char *value, int length);
int sendto(unsigned s, char *buf, int length, int flags, char *to, int to_length);
int closesocket(unsigned s);
int WSACleanup();

#pragma import iphlpapi.dll
unsigned IcmpCreateFile();
unsigned IcmpSendEcho(unsigned h, unsigned to, char *data, int size, char *options, char *reply, unsigned reply_size,
                      unsigned timeout);
int IcmpCloseHandle(unsigned h);
int GetAdaptersInfo(char *info, char *size);

#pragma import kernel32.dll
void Sleep(unsigned ms);

enum {
    WOL_PORT = 9,
    SENDS = 3,                      // magic packets, 300 ms apart
    WAIT_SECONDS = 120,             // how long to wait for the PC to answer a ping
    MAX_NETS = 16,                  // broadcast addresses at most
    // in an IP_ADAPTER_INFO: the next one, its first address and its mask (texts "192.168.1.20")
    ADAPTER_NEXT = 0, ADAPTER_IP = 432, ADAPTER_MASK = 448
};

char pc[8];                         // the MAC of the PC
char pc_ip[4];                      // its address, when one was given
char packet[102];                   // the magic packet
char wsa_data[400];                 // WSADATA: what WSAStartup tells (not used)
char to_addr[16];                   // sockaddr_in: family 2, the port and the address big endian, 8 zeros
char on[4];                         // the int 1 for setsockopt
char ping_data[32];
char reply[128];                    // ICMP_ECHO_REPLY: its address, its status (0: an answer), ...; the data
char adapters[16384];               // what GetAdaptersInfo tells: one IP_ADAPTER_INFO for each network card
char adapters_size[4];              // the size of adapters (in), the size needed (out)
char net_ip[4];
char net_mask[4];
char nets[MAX_NETS * 4];            // the broadcast addresses, nets_count of them
int nets_count = 0;

// the MAC of the PC to wake: put yours here (Windows: "ipconfig /all", the physical address of the network card)
char *pc_mac() {
    return "02:00:00:12:34:56";
}

// a hex digit, -1 if c is none
int hex_value(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// the MAC at the start of s ("02:00:00:12:34:56" or "02-00-00-12-34-56") into pc: the length of it (17), or -1
int parse_mac(char *s) {
    int p = 0;
    for (int i = 0; i < 6; i++) {
        int hi = hex_value(s[p]);
        int lo = hex_value(s[p + 1]);
        if (hi < 0 || lo < 0) return -1;
        pc[i] = hi * 16 + lo;
        p += 2;
        if (i < 5) {
            if (s[p] != ':' && s[p] != '-') return -1;
            p++;
        }
    }
    if (s[p] != 0 && s[p] != ' ') return -1;
    return p;
}

// the text s an IPv4 address ("192.168.1.20")? Then it into the 4 bytes at ip and 1, else 0
int parse_ip(char *s, char *ip) {
    int k = 0;
    for (int part = 0; part < 4; part++) {
        if (s[k] < '0' || s[k] > '9') return 0;
        int v = 0;
        while (s[k] >= '0' && s[k] <= '9') {
            v = v * 10 + s[k] - '0';
            if (v > 255) return 0;
            k++;
        }
        ip[part] = v;
        if (part < 3) {
            if (s[k] != '.') return 0;
            k++;
        }
    }
    return s[k] == 0 || s[k] == ' ';
}

// the broadcast address of each network of the PC into nets (the address of a card, the bits its mask does not
// have 1); 255.255.255.255 when Windows tells none
void find_nets() {
    nets_count = 0;
    adapters_size[0] = 0;
    adapters_size[1] = 0x40;                    // 16384
    if (GetAdaptersInfo(adapters, adapters_size) == 0) {
        char *p = adapters;
        while (p != 0 && nets_count < MAX_NETS) {
            if (parse_ip(p + ADAPTER_IP, net_ip) && parse_ip(p + ADAPTER_MASK, net_mask) && net_ip[0] != 0) {
                for (int i = 0; i < 4; i++) nets[nets_count * 4 + i] = net_ip[i] | (~net_mask[i] & 255);
                nets_count++;
            }
            p = (char *)(p[ADAPTER_NEXT] | (p[ADAPTER_NEXT + 1] << 8) | (p[ADAPTER_NEXT + 2] << 16)
                         | (p[ADAPTER_NEXT + 3] << 24));
        }
    }
    if (nets_count == 0) {
        for (int i = 0; i < 4; i++) nets[i] = 255;
        nets_count = 1;
    }
}

// SENDS magic packets to all of each network: 0, or the step that failed
int send_magic() {
    if (WSAStartup(0x0202, wsa_data) != 0) return 1;
    unsigned s = socket(2, 2, 17);              // AF_INET, SOCK_DGRAM, IPPROTO_UDP
    if (s == 0xFFFFFFFF) return 2;
    on[0] = 1;
    setsockopt(s, 0xFFFF, 0x20, on, 4);         // SOL_SOCKET, SO_BROADCAST
    to_addr[0] = 2;                             // AF_INET
    to_addr[2] = WOL_PORT >> 8;
    to_addr[3] = WOL_PORT & 255;
    // 6 x FF, 16 x the MAC
    for (int i = 0; i < 6; i++) packet[i] = 0xFF;
    for (int k = 0; k < 16; k++) {
        for (int i = 0; i < 6; i++) packet[6 + k * 6 + i] = pc[i];
    }
    find_nets();
    for (int attempt = 0; attempt < SENDS; attempt++) {
        for (int n = 0; n < nets_count; n++) {
            for (int i = 0; i < 4; i++) to_addr[4 + i] = nets[n * 4 + i];
            int r = sendto(s, packet, 102, 0, to_addr, 16);
            print("magic packet for ");
            print_mac(pc);
            print(" to ");
            print_ip(to_addr + 4);
            put_char(':');
            print_int(WOL_PORT);
            if (r != 102) {
                print(": error ");
                print_int(r);
            }
            println("");
        }
        Sleep(300);
    }
    closesocket(s);
    WSACleanup();
    return 0;
}

// a ping to pc_ip every two seconds until it answers: "192.168.1.20 answers after 14 s", or that it did not
void wait_for_pc() {
    print("waiting for ");
    print_ip(pc_ip);
    println(" to answer a ping");
    unsigned h = IcmpCreateFile();
    if (h == 0xFFFFFFFF) {
        println("IcmpCreateFile: error");
        return;
    }
    // the address as IcmpSendEcho takes it: its 4 bytes in memory, read as one unsigned
    unsigned to = (unsigned)pc_ip[0] | ((unsigned)pc_ip[1] << 8) | ((unsigned)pc_ip[2] << 16)
                  | ((unsigned)pc_ip[3] << 24);
    int t0 = millis();
    while (millis() - t0 < WAIT_SECONDS * 1000) {
        int t1 = millis();
        // no answer yet is no error here: the PC is still asleep
        if (IcmpSendEcho(h, to, ping_data, 32, (char *)0, reply, 128, 2000) != 0 && reply[4] == 0 && reply[5] == 0) {
            print_ip(pc_ip);
            print(" answers after ");
            print_int((millis() - t0) / 1000);
            println(" s");
            IcmpCloseHandle(h);
            return;
        }
        int rest = 2000 - (millis() - t1);
        if (rest > 0) Sleep((unsigned)rest);
    }
    IcmpCloseHandle(h);
    print_ip(pc_ip);
    print(" did not answer within ");
    print_int(WAIT_SECONDS);
    println(" s");
}

int main() {
    println("Wake-on-LAN");
    char *a = args();
    if (a[0] == 0) a = pc_mac();
    int k = parse_mac(a);
    if (k < 0) {
        print("not a MAC: ");
        println(a);
        println("wol end");
        return 1;
    }
    int has_ip = 0;
    if (a[k] == ' ') {
        while (a[k] == ' ') k++;
        if (a[k] != 0) {
            if (!parse_ip(a + k, pc_ip)) {
                print("not an address: ");
                println(a + k);
                println("wol end");
                return 1;
            }
            has_ip = 1;
        }
    }
    int r = send_magic();
    if (r != 0) {
        print("winsock: error in step ");
        print_int(r);
        println("");
        return 1;
    }
    if (has_ip) wait_for_pc();
    println("wol end");
    return 0;
}
