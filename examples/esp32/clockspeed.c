// Clockspeed: the same work at each clock of the core, and the time it takes. cpu_clock (include "cpuclock.c")
// sets the clock: 80, 160 or 240 MHz from the PLL, 40, 20, 10, 8, 5, 4, 2 or 1 MHz from the crystal (less current; not
// while the WiFi runs: then cpu_clock gives -1, and "wlan off" in the console switches it off); 0 only asks. millis()
// and the terminal go on right at each clock. At the end the program sets the clock it found again (the console keeps
// the clock a program leaves). Start it with F9, or upload it and type "clockspeed" in the console.

#pragma target esp32

#include "console.c"
#include "cpuclock.c"

int wifi_on;  // 1: the WiFi runs, the clocks from the crystal (40 MHz and below) are not possible

// the same work at each clock: a loop of shifts and xor
int work() {
    int s = 0;
    for (int i = 0; i < 100000; i++)
        s += i ^ (s >> 3);
    return s;
}

// the core at mhz, then the work and its time
void run_at(int mhz) {
    int got = cpu_clock(mhz);
    print("  ");
    print_int(mhz);
    print(" MHz: ");
    if (got < 0) {
        if (wifi_on && mhz <= 40)
            println("not possible: the WiFi is on");
        else
            println("not possible");
        return;
    }
    int start = millis();
    work();
    print_int(millis() - start);
    println(" ms");
}

void main() {
    int start = cpu_clock(0);
    print("clockspeed: the console runs the core at ");
    print_int(start);
    println(" MHz");
    // 40 MHz comes from the crystal: not possible means the WiFi runs
    wifi_on = cpu_clock(40) < 0;
    cpu_clock(start);
    if (wifi_on)
        println("The WiFi is on: the clocks from the crystal (40 MHz and below) need it off "
                "(\"wlan off\" in the console, \"wlan on\" afterwards).");
    run_at(240);
    run_at(160);
    run_at(80);
    run_at(40);
    run_at(20);
    run_at(10);
    run_at(2);
    run_at(1);
    run_at(13);
    println("(13 MHz is no whole part of 40 MHz)");
    cpu_clock(start);
}
