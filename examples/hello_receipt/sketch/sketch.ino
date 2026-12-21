// SPDX-License-Identifier: MPL-2.0

// MCU side of the jimbruges:thermal_printer brick, for PRINTER_PORT=serial.
// Copy the printer section, the Bridge.provide_safe() lines and updatePrinter()
// into your own sketch. Taken from BirdBox (github.com/jimbruges/birdbox).

#include <Arduino_RouterBridge.h>

// Optional thermal printer on a hardware UART (3.3 V logic: an RS-232 printer
// needs a MAX3232-style level shifter in between):
// - Serial3 on the SCL/SDA header pins: D21 (SCL, TX) to the printer's RX, D20
//   (SDA, RX) from its TX. Recommended: nothing else uses this UART.
// - Serial1 on D1 (TX) / D0 (RX). This is also the Zephyr console, so the boot
//   banner is printed on every MCU reset.
// The app picks one with printer_begin(baud, port).
arduino::ZephyrSerial* printerPort = &Serial3;
#define PRINTER (*printerPort)
bool printerStarted = false;

// Optional busy line: the printer's CTS output (high = busy, its 3 KB buffer is
// full). When wired to a pin, sending pauses while it's high. -1 = not used.
int printerBusyPin = -1;
int printerBusyLevel = HIGH;  // the level that means busy (MARK = high on a TTL port)

// Without the busy line, sending is paced so the printer never falls behind:
// at most printRate bytes per second (0 = as fast as the baud rate allows).
long printRate = 0;
float printAllowance = 0;
unsigned long printPacedAt = 0;
const float PRINT_BURST = 256;  // bytes that may go out at once

// --- Rail ------------------------------------------------------------------

// --- Printer -----------------------------------------------------------------
// The Python app renders each receipt and streams the ESC/POS bytes here as
// base64 chunks. They're queued in a ring buffer and drained to the UART from
// loop() as fast as the baud rate allows, so printing never stalls the sketch.

const int PRINT_BUFFER_SIZE = 4096;
uint8_t printBuffer[PRINT_BUFFER_SIZE];
int printHead = 0;   // next byte to send
int printCount = 0;  // bytes waiting

int printFree() {
    return PRINT_BUFFER_SIZE - printCount;
}

int b64value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

void printer_begin(int baud, int port) {
    if (printerStarted) {
        PRINTER.end();
    }
    printerPort = port == 1 ? &Serial1 : &Serial3;
    PRINTER.begin(baud);
    printerStarted = true;
    printHead = printCount = 0;
}

// Queue one base64 chunk. Returns the free space left, or -1 (nothing queued)
// if the chunk doesn't fit yet; the app waits and sends it again.
int printer_write(String chunk) {
    int bytes = chunk.length() / 4 * 3;
    if (bytes > printFree()) {
        return -1;
    }
    uint32_t acc = 0;
    int bits = 0;
    for (unsigned int i = 0; i < chunk.length(); i++) {
        int v = b64value(chunk[i]);
        if (v < 0) {
            continue;  // '=' padding
        }
        acc = (acc << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            printBuffer[(printHead + printCount) % PRINT_BUFFER_SIZE] = (acc >> bits) & 0xFF;
            printCount++;
        }
    }
    return printFree();
}

int printer_free() {
    return printFree();
}

void printer_set_rate(int bytesPerSecond) {
    printRate = bytesPerSecond > 0 ? bytesPerSecond : 0;
    printAllowance = 0;
    printPacedAt = millis();
}

void printer_set_busy_pin(int pin, int busyWhenHigh) {
    if (pin == 0 || pin == 1 || pin > 21) {
        pin = -1;
    }
    printerBusyPin = pin;
    printerBusyLevel = busyWhenHigh ? HIGH : LOW;
    if (pin >= 0) {
        pinMode(pin, INPUT);
    }
}

// ESC/POS "transmit status" (DLE EOT 1). Returns the printer's status byte, -1
// if it didn't answer (not connected, or its TX isn't wired to D0), or -2 while
// a print is still going out.
int printer_status() {
    if (!printerStarted) {
        return -1;
    }
    if (printCount > 0) {
        return -2;
    }
    while (PRINTER.available()) {
        PRINTER.read();
    }
    const uint8_t query[] = {0x10, 0x04, 0x01};
    PRINTER.write(query, sizeof(query));
    unsigned long started = millis();
    while (millis() - started < 150) {
        if (PRINTER.available()) {
            return PRINTER.read();
        }
    }
    return -1;
}

// The busy line's level right now: 1 busy, 0 ready, -1 no pin set.
int printer_busy() {
    if (printerBusyPin < 0) {
        return -1;
    }
    return digitalRead(printerBusyPin) == printerBusyLevel ? 1 : 0;
}

void updatePrinter() {
    if (!printerStarted) {
        return;
    }
    if (printerBusyPin >= 0 && digitalRead(printerBusyPin) == printerBusyLevel) {
        return;  // printer buffer full: wait for it to catch up
    }
    // Small runs keep the reaction to the busy line quick.
    int room = min(PRINTER.availableForWrite(), printerBusyPin >= 0 ? 32 : 4096);
    if (printRate > 0) {
        unsigned long now = millis();
        printAllowance = min(PRINT_BURST, printAllowance + (now - printPacedAt) * printRate / 1000.0f);
        printPacedAt = now;
        room = min(room, (int)printAllowance);
        printAllowance -= max(0, min(room, printCount));
    }
    while (room > 0 && printCount > 0) {
        int run = min(min(room, printCount), PRINT_BUFFER_SIZE - printHead);
        PRINTER.write(printBuffer + printHead, run);
        printHead = (printHead + run) % PRINT_BUFFER_SIZE;
        printCount -= run;
        room -= run;
    }
}

void setup() {
    Bridge.begin();
    Bridge.provide_safe("printer_begin", printer_begin);
    Bridge.provide_safe("printer_write", printer_write);
    Bridge.provide_safe("printer_free", printer_free);
    Bridge.provide_safe("printer_status", printer_status);
    Bridge.provide_safe("printer_set_busy_pin", printer_set_busy_pin);
    Bridge.provide_safe("printer_set_rate", printer_set_rate);
    Bridge.provide_safe("printer_busy", printer_busy);
}

void loop() {
    updatePrinter();
}
