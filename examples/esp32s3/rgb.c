// RGB: the RGB LED of the ESP32-S3 board (a WS2812 at GPIO 48, as on the ESP32-S3 DevKitC): red, green and blue,
// half a second each, then once around the colour wheel; three rounds, then the LED goes off and the program ends
// (back to the console). Start it with F9. A board with its WS2812 at another pin: set RGB_PIN below.
//
// A WS2812 takes 24 bits (green, red, blue, the high bit first): a 0 is high for 0.35 us, a 1 for 0.7 us, each bit
// 1.25 us; low for more than 50 us takes the colour. Such short times are a job for the RMT (Remote Control
// Transceiver): it sends a list of pulses on its own, each entry two of them with their level and their length in
// ticks. Here it counts the 40 MHz of the crystal (a tick is 25 ns), whatever the clock of the core is.
//
// The registers (ESP32-S3 Technical Reference Manual, chapters "Remote Control Peripheral" and "IO MUX and GPIO
// Matrix"; ESP-IDF components/soc/esp32s3/include/soc: rmt_reg.h, gpio_sig_map.h, system_reg.h):
//   SYSTEM_PERIP_CLK_EN0 (0x600C0018), SYSTEM_PERIP_RST_EN0 (0x600C0020): bit 9 the clock and the reset of the RMT
//   RMT_SYS_CONF (0x600160C0): CLK_EN bit 31, SCLK_ACTIVE bit 26, SCLK_SEL bits 25..24 (3: the crystal), SCLK_DIV_NUM
//     bits 11..4 (0: divided by 1), MEM_FORCE_PU bit 3, MEM_CLK_FORCE_ON bit 1, APB_FIFO_MASK bit 0 (the RAM of the
//     RMT written directly)
//   RMT_CH0CONF0 (0x60016020): TX_START bit 0, MEM_RD_RST bit 1, APB_MEM_RST bit 2, IDLE_OUT_EN bit 6 (low when idle),
//     DIV_CNT bits 15..8 (1), MEM_SIZE bits 19..16 (1 block), CARRIER_EN bit 21 (on after a reset: off here),
//     CONF_UPDATE bit 24
//   RMT_INT_RAW (0x60016070), RMT_INT_CLR (0x6001607C): bit 0 channel 0 has sent all
//   the RAM of channel 0 (0x60016800): 48 entries; bits 14..0 the length of the first pulse, bit 15 its level, bits
//     30..16 and 31 the second one; an entry 0 ends the list
//   IO_MUX_GPIOn (0x60009004 + 4 * n): 0x1800 = the function GPIO, drive 2
//   GPIO_FUNCn_OUT_SEL_CFG (0x60004554 + 4 * n): 81 = RMT_SIG_OUT0 on the pad, bit 10: enabled by GPIO_ENABLE
//   GPIO_ENABLE_W1TS (0x60004024) for GPIO 0..31, GPIO_ENABLE1_W1TS (0x60004030) for GPIO 32..48

#pragma target esp32s3
#include "console.c"

enum {
    RGB_PIN = 48,      // the WS2812 of the board
    ROUNDS = 3,
    BRIGHT = 40,       // red, green and blue alone (up to 255: very bright)

    PERIP_CLK_EN0 = 0x18 / 4,  // in system[]
    PERIP_RST_EN0 = 0x20 / 4,
    RMT_BIT = 512,             // bit 9
    CH0CONF0 = 0x20 / 4,       // in rmt[]
    INT_RAW = 0x70 / 4,
    INT_CLR = 0x7C / 4,
    SYS_CONF = 0xC0 / 4,
    TX_START = 1,
    MEM_RD_RST = 2,
    APB_MEM_RST = 4,
    CONF_UPDATE = 0x1000000,   // bit 24
    // channel 0: idle low (bit 6), a tick of the clock of the RMT (DIV_CNT 1), one block of RAM, no carrier
    CH0 = 0x10140,
    // the pulses of a bit: high, then low (in ticks of 25 ns)
    BIT0 = 0x248000 + 14,      // 0.35 us high (14 ticks, bit 15 the level), 0.9 us low (36 << 16)
    BIT1 = 0x168000 + 28       // 0.7 us high (28 ticks), 0.55 us low (22 << 16)
};

unsigned *system_regs = (unsigned *)0x600C0000;  // SYSTEM: the clocks and resets of the peripherals
unsigned *rmt = (unsigned *)0x60016000;          // the RMT
unsigned *rmtmem = (unsigned *)0x60016800;       // the RAM of channel 0
unsigned *gpio = (unsigned *)0x60004000;         // the GPIO registers
unsigned *iomux = (unsigned *)0x60009000;        // IO_MUX: the function of each pin

#pragma at 0x40000600
void ets_delay_us(int us);                       // a function of the ROM of the S3

// the clock of the RMT on, a reset, channel 0 for the LED, its signal on RGB_PIN
void rmt_setup() {
    system_regs[PERIP_CLK_EN0] = system_regs[PERIP_CLK_EN0] | (unsigned)RMT_BIT;
    system_regs[PERIP_RST_EN0] = system_regs[PERIP_RST_EN0] | (unsigned)RMT_BIT;
    system_regs[PERIP_RST_EN0] = system_regs[PERIP_RST_EN0] & ~(unsigned)RMT_BIT;
    // the crystal, divided by 1; its RAM on and written directly
    rmt[SYS_CONF] = 0x8000000B | (unsigned)(1 << 26) | (unsigned)(3 << 24);
    rmt[CH0CONF0] = (unsigned)CH0;
    // the pin: a GPIO, the signal of the RMT on it, an output
    iomux[1 + RGB_PIN] = 0x1800;
    gpio[0x554 / 4 + RGB_PIN] = 81 | 1024;
    if (RGB_PIN < 32)
        gpio[0x24 / 4] = (unsigned)(1 << RGB_PIN);
    else
        gpio[0x30 / 4] = (unsigned)(1 << (RGB_PIN - 32));
}

// the colour (green, red, blue: 8 bits each) to the LED
void send(int grb) {
    for (int i = 0; i < 24; i++) {
        if ((grb & (0x800000 >> i)) != 0)
            rmtmem[i] = (unsigned)BIT1;
        else
            rmtmem[i] = (unsigned)BIT0;
    }
    rmtmem[24] = 0;
    // from the start of the RAM, then go
    rmt[CH0CONF0] = (unsigned)(CH0 | MEM_RD_RST | APB_MEM_RST);
    rmt[CH0CONF0] = (unsigned)CH0;
    rmt[INT_CLR] = 1;
    rmt[CH0CONF0] = (unsigned)(CH0 | CONF_UPDATE);
    rmt[CH0CONF0] = (unsigned)(CH0 | TX_START);
    // 24 bits take 30 us
    for (int t = 0; t < 100; t++) {
        if ((rmt[INT_RAW] & 1) != 0)
            break;
        ets_delay_us(10);
    }
    rmt[INT_CLR] = 1;
    ets_delay_us(100);  // low for more than 50 us: the LED takes the colour
}

// red, green and blue (0 .. 255 each) in the order of the WS2812
int colour(int r, int g, int b) {
    return (g << 16) | (r << 8) | b;
}

// a point of the colour wheel (0 .. 191): red, green, blue and back to red, not too bright
int wheel(int h) {
    if (h < 64)
        return colour(63 - h, h, 0);
    if (h < 128)
        return colour(0, 127 - h, h - 64);
    return colour(h - 128, 0, 191 - h);
}

void main() {
    println("rgb: the RGB LED, red, green, blue and the colour wheel, three rounds");
    rmt_setup();
    for (int round = 0; round < ROUNDS; round++) {
        send(colour(BRIGHT, 0, 0));
        ets_delay_us(500000);
        send(colour(0, BRIGHT, 0));
        ets_delay_us(500000);
        send(colour(0, 0, BRIGHT));
        ets_delay_us(500000);
        for (int h = 0; h < 192; h++) {
            send(wheel(h));
            ets_delay_us(15000);
        }
    }
    send(0);
    println("rgb end");
}
