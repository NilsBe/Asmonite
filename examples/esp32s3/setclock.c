// Setclock: the clock of the core for the console and every program after it, until a reset. Upload it, then type
// in the console (or with F9: the MHz in Run > Parameters):
//   setclock 240      the core at 240 MHz from now on (also 160, 80; 40, 20, 10 with the WiFi off)
//   setclock          says the clock now
// The console keeps the clock a program leaves (cpu_clock of cpuclock.c); info and the Board Manager (the line
// "CPU clock") show it, and the WiFi keeps it too. After a reset the console runs at its own clock again (40 MHz, 160
// with the WiFi); for another clock from the start, make a program for boot ("boot <name>") that calls cpu_clock.

#pragma target esp32s3

#include "console.c"
#include "cpuclock.c"

// the number at the start of a ("240"), -1 when there is none
int number(char *a) {
    int k = 0;
    while (a[k] == ' ')
        k++;
    if (a[k] < '0' || a[k] > '9')
        return -1;
    int v = 0;
    while (a[k] >= '0' && a[k] <= '9') {
        v = v * 10 + a[k] - '0';
        k++;
    }
    return v;
}

void main() {
    int mhz = number(args());
    if (mhz <= 0) {
        print("the core runs at ");
        print_int(cpu_clock(0));
        println(" MHz (setclock <MHz> sets another: 240, 160, 80; 40, 20, 10 with the WiFi off)");
        return;
    }
    int got = cpu_clock(mhz);
    if (got < 0) {
        print_int(mhz);
        print(" MHz is not possible");
        if (mhz == 40 || mhz == 20 || mhz == 10)
            println(" while the WiFi runs (\"wlan off\" first)");
        else
            println(": 240, 160, 80, 40, 20 or 10");
        return;
    }
    print("the core runs at ");
    print_int(got);
    println(" MHz now, also after this program (until a reset)");
}
