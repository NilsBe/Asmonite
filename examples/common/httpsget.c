// HTTPS GET: like httpget, but encrypted with TLS 1.3. The board connects to the network it keeps (wlan set in the
// console), gets an address by DHCP, finds the server by DNS, opens a TCP connection to its port 443, makes the TLS
// handshake with it and asks for a page through it. It shows how long the handshake took, the status line and the
// header lines of the answer, the title of the page, how many bytes came and how long it all took. The same source
// for the ESP32, the ESP32-S3, the ESP32-C3, the ESP32-S31, the Pico W and the Pico 2 W: include "tls.c" takes
// the TLS of cBelle (and with it TCP, SHA-256, ChaCha20-Poly1305 and X25519) from cBelle\lib. Start it with F9, or
// upload it and type "httpsget" in the console (an argument can only be given there).
//
// "httpsget" in the console asks example.com for "/"; with an argument that address: "httpsget www.google.com/",
// "httpsget https://github.com/". TLS 1.3 only, with the cipher suite TLS_CHACHA20_POLY1305_SHA256 and the key
// exchange X25519: most servers have them; one without them answers with an alert ("handshake_failure", 40).
//
// NOT CHECKED YET: the certificate of the server. The connection is encrypted and the server's Finished is checked,
// but whoever sits between the board and the server could pose as the server. Do not send passwords with it.
//
// The handshake costs two X25519 computations (the board's own key, then the shared secret): about 0.8 s each on an
// ESP32. Not on the ESP32-C3 yet: the program (TLS needs a buffer of 16 KB for a record) is larger than the RAM it
// has for programs there.
// too large for: esp32c3
#include "console.c"
#include "tls.c"

enum { HTTP_KEEP = 4096 };  // the first bytes of the answer are kept in http_reply: the header lines, the title
char url_host[80];  // the server, from the argument
char url_path[200];  // the page on it
int url_port = 443;
char url_ip[4];  // the address of the server
char http_request[400];
char http_reply[4096];
char http_part[512];

// the address asked for without an argument
char *default_address() {
    return "example.com/";
}

// the text s at the start of t? 1 or 0
int starts_with(char *t, char *s) {
    int k = 0;
    while (s[k] != 0) {
        if (t[k] != s[k])
            return 0;
        k++;
    }
    return 1;
}

// the text s at http_request + w: the place after it
int put_text(int w, char *s) {
    int k = 0;
    while (s[k] != 0) {
        http_request[w] = s[k];
        w++;
        k++;
    }
    return w;
}

// the address a ("https://name:port/path", "name/path", "name") into url_host, url_port and url_path: 1, or 0 with
// a message
int split_address(char *a) {
    int k = 0;
    if (starts_with(a, "http://")) {
        println("http: that is httpget; this one is for https");
        return 0;
    }
    if (starts_with(a, "https://"))
        k = 8;
    int n = 0;
    while (a[k] != 0 && a[k] != '/' && a[k] != ':' && a[k] != ' ') {
        if (n >= 79) {
            println("the name of the server is too long");
            return 0;
        }
        url_host[n] = a[k];
        n++;
        k++;
    }
    url_host[n] = 0;
    if (n == 0) {
        println("no server in the address");
        return 0;
    }
    url_port = 443;
    if (a[k] == ':') {
        k++;
        url_port = 0;
        while (a[k] >= '0' && a[k] <= '9' && url_port <= 65535) {
            url_port = url_port * 10 + a[k] - '0';
            k++;
        }
        if (url_port <= 0 || url_port > 65535) {
            println("not a port");
            return 0;
        }
    }
    n = 0;
    if (a[k] != '/') {
        url_path[0] = '/';
        n = 1;
    }
    while (a[k] != 0 && a[k] != ' ') {
        if (n >= 199) {
            println("the path is too long");
            return 0;
        }
        url_path[n] = a[k];
        n++;
        k++;
    }
    url_path[n] = 0;
    return 1;
}

// the request for url_path at url_host into http_request: its length
int make_request() {
    int w = put_text(0, "GET ");
    w = put_text(w, url_path);
    w = put_text(w, " HTTP/1.0\r\nHost: ");
    w = put_text(w, url_host);
    if (url_port != 443) {
        http_request[w] = ':';
        w++;
        // the port in digits
        int digits = 1;
        while (digits * 10 <= url_port)
            digits *= 10;
        while (digits > 0) {
            http_request[w] = '0' + url_port / digits % 10;
            w++;
            digits /= 10;
        }
    }
    w = put_text(w, "\r\nUser-Agent: cBelle\r\nConnection: close\r\n\r\n");
    return w;
}

// the place of the text s in the n bytes at p, -1 if it is not there
int find(char *p, int n, char *s) {
    int k = text_len(s);
    for (int i = 0; i < n - k + 1; i++) {
        if (same(p + i, s, k))
            return i;
    }
    return -1;
}

// the bytes at p up to CR, LF or the byte c (or n of them) as a line
void print_line(char *p, int n, int c) {
    for (int i = 0; i < n; i++) {
        if (p[i] == 13 || p[i] == 10 || p[i] == c)
            break;
        put_char(p[i]);
    }
    println("");
}

// the status line and the header lines of the n bytes in http_reply, "  " before each; the place of the page after
// the empty line, or n when it is not in them
int print_head(int n) {
    int k = 0;
    while (k < n) {
        if (http_reply[k] == 13 || http_reply[k] == 10) {
            // the empty line: CR LF (or LF alone)
            if (http_reply[k] == 13)
                k++;
            return k + 1;
        }
        print("  ");
        print_line(http_reply + k, n - k, 0);
        while (k < n && http_reply[k] != 10)
            k++;
        k++;
    }
    return n;
}

// the request to url_ip, the answer shown
void https_get() {
    print("GET https://");
    print(url_host);
    if (url_port != 443) {
        put_char(':');
        print_int(url_port);
    }
    print(url_path);
    print("  (");
    print_ip(url_ip);
    println(")");
    int t0 = wifi_millis();
    int e = tls_connect(url_ip, url_port, url_host);
    if (e != TLS_OK) {
        print("tls: ");
        print(tls_error_text(e));
        if (e == TLS_ALERT) {
            print(" (alert ");
            print_int(tls_alert);
            print(")");
        }
        println("");
        if (e == TLS_ALERT && (tls_alert == 40 || tls_alert == 70))
            println("  (the server may not have TLS 1.3 with ChaCha20-Poly1305 and X25519)");
        return;
    }
    print("TLS 1.3 in ");
    print_int(wifi_millis() - t0);
    println(" ms (ChaCha20-Poly1305, X25519; the certificate NOT checked)");
    if (tls_send(http_request, make_request()) < 0) {
        println("tls: the request did not go out");
        tls_close();
        return;
    }
    int total = 0;
    int have = 0;
    while (1) {
        int k = tls_recv(http_part, 512, 5000);
        if (k <= 0)
            break;
        if (have + k <= HTTP_KEEP) {
            copy(http_reply + have, http_part, k);
            have += k;
        }
        total += k;
    }
    int t1 = wifi_millis();
    tls_close();
    if (total == 0) {
        println("no answer within 5 s");
        return;
    }
    println("the answer:");
    int body = print_head(have);
    int i = find(http_reply + body, have - body, "<title>");
    if (i >= 0) {
        print("title: ");
        print_line(http_reply + body + i + 7, have - body - i - 7, '<');
    }
    print_int(total);
    print(" bytes in ");
    print_int(t1 - t0);
    print(" ms, the page ");
    print_int(total - body);
    println(" bytes");
}

void main() {
    println("HTTPS GET");
    char *a = args();
    if (a[0] == 0)
        a = default_address();
    if (!split_address(a)) {
        println("httpsget end");
        return;
    }
    net_init();
    print_network();
    int r = wifi_connect_saved();
    if (r != 0) {
        print("wifi_connect: error ");
        print_int(r);
        print(" (");
        print(wifi_error_text(r));
        println(")");
    } else if (!dhcp_run()) {
        println("dhcp: no answer");
    } else if (!dns_lookup(url_host, url_ip)) {
        print("dns: no address for ");
        println(url_host);
    } else {
        https_get();
    }
    wifi_done();
    println("httpsget end");
}
