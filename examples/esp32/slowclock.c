// Slowclock: the LED blinks at a clock of a few kHz, as evenly as at 40 MHz. cpu_clock_khz (include "cpuclock.c")
// takes the core down to 39 kHz from the crystal and down to about 5 kHz from the RC_FAST oscillator of the chip (it
// draws less current then). Below 1 MHz the terminal is silent and millis() counts wrong, so the program counts cycles:
// at the start it measures how many cycles a round of count() takes (at 40 MHz, by millis()), then half a second at
// any clock is as many rounds as the clock has cycles in it. At each clock the LED blinks four times, once a second.
// Not while the WiFi runs (it needs 80 MHz at least): "wlan off" in the console first, "wlan on" afterwards.
// The line before each clock comes at 40 MHz, the line after it too. At the end the program sets the clock it found
// again (the console keeps the clock a program leaves; below 1 MHz it takes 40 MHz). Start it with F9, or upload it
// and type "slowclock" in the console.

#pragma target esp32

#include "console.c"
#include "cpuclock.c"

enum {
    LED_PIN = 2,  // the LED of the ESP32 DevKit V1 (another board: see examples/common/blink.c)
    LED_LOW = 0,  // 1: the LED lights when its pin is low
    BLINKS = 4
};

int cyc100;  // the cycles of a round of count() * 100

// n rounds of a loop
void count(int n) {
    int i = 0;
    while (i < n)
        i++;
}

// the LED on (1) or off (0)
void set_led(int on) {
    if (LED_LOW)
        gpio_write(LED_PIN, 1 - on);
    else
        gpio_write(LED_PIN, on);
}

// half a second at a clock of khz: khz * 500 cycles
void half_second(int khz) {
    count(khz * 50000 / cyc100);
}

// the core at khz, BLINKS blinks, back at 40 MHz
void blink_at(int khz) {
    print("  ");
    print_int(khz);
    println(" kHz ...");
    int got = cpu_clock_khz(khz);
    if (got > 0) {
        for (int b = 0; b < BLINKS; b++) {
            set_led(1);
            half_second(got);
            set_led(0);
            half_second(got);
        }
    }
    cpu_clock_khz(40000);
    if (got > 0) {
        print("    blinked at ");
        print_int(got);
        println(" kHz");
    } else {
        println("    not possible now (the WiFi on? \"wlan off\" in the console)");
    }
}

void main() {
    println("slowclock: the LED blinks once a second at each clock");
    int start = cpu_clock_khz(0);
    if (cpu_clock_khz(40000) != 40000) {
        println("40 MHz is not possible now: the WiFi runs (\"wlan off\" in the console)");
        return;
    }
    gpio_output(LED_PIN);
    int t = millis();
    count(200000);
    cyc100 = (millis() - t) * 40000 / 2000;  // ms * kHz = cycles; / 200000 rounds * 100
    blink_at(40000);
    blink_at(4000);
    blink_at(1000);
    blink_at(100);
    blink_at(10);
    blink_at(5);
    cpu_clock_khz(start);
    println("end");
}
