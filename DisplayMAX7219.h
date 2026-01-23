#ifndef DISPLAY_MAX7219_H
#define DISPLAY_MAX7219_H

#include <SPI.h>
#include "Config.h"

// MAX7219 Register Addresses
#define MAX7219_REG_NOOP        0x00
#define MAX7219_REG_DIGIT0      0x01
#define MAX7219_REG_DIGIT1      0x02
#define MAX7219_REG_DIGIT2      0x03
#define MAX7219_REG_DIGIT3      0x04
#define MAX7219_REG_DIGIT4      0x05
#define MAX7219_REG_DIGIT5      0x06
#define MAX7219_REG_DIGIT6      0x07
#define MAX7219_REG_DIGIT7      0x08
#define MAX7219_REG_DECODEMODE  0x09
#define MAX7219_REG_INTENSITY   0x0A
#define MAX7219_REG_SCANLIMIT   0x0B
#define MAX7219_REG_SHUTDOWN    0x0C
#define MAX7219_REG_DISPLAYTEST 0x0F

class DisplayMAX7219 {
public:
    static void setup() {
        pinMode(MAX7219_CS_PIN, OUTPUT);
        digitalWrite(MAX7219_CS_PIN, HIGH);

        SPI.begin(); 
        SPI.setBitOrder(MSBFIRST);
        SPI.setDataMode(SPI_MODE0);
        SPI.setClockDivider(SPI_CLOCK_DIV16);

        writeRegister(MAX7219_REG_DISPLAYTEST, 0);
        writeRegister(MAX7219_REG_SCANLIMIT, 7);
        writeRegister(MAX7219_REG_DECODEMODE, 0xFF); // Code B for all
        writeRegister(MAX7219_REG_INTENSITY, 8);
        writeRegister(MAX7219_REG_SHUTDOWN, 1);
        
        clear();
    }

    static void setIntensity(byte intensity) {
        if (intensity > 15) intensity = 15;
        writeRegister(MAX7219_REG_INTENSITY, intensity);
    }

    static void clear() {
        for (int i = 0; i < 8; i++) {
            writeRegister(MAX7219_REG_DIGIT0 + i, 0x0F); // Blank
        }
    }

    static void showNumber(long number) {
        if (number > 99999999) number = 99999999;
        if (number < -9999999) number = -9999999;

        bool negative = number < 0;
        if (negative) number = -number;

        for (int i = 0; i < 8; i++) {
            if (number == 0 && i > 0) {
                 if (negative) {
                     writeRegister(MAX7219_REG_DIGIT0 + i, 0x0A); // Minus
                     negative = false;
                 } else {
                     writeRegister(MAX7219_REG_DIGIT0 + i, 0x0F); // Blank
                 }
            } else {
                int digit = number % 10;
                writeRegister(MAX7219_REG_DIGIT0 + i, digit);
                number /= 10;
            }
        }
    }

    // Show double with 1 decimal place (e.g. 123.4)
    static void showDistance(double dist) {
        if (dist < 0) dist = 0.0;
        if (dist > 9999999.9) dist = 9999999.9;

        // Convert to integer with 1 decimal precision (e.g. 123.4 -> 1234)
        long val = (long)(dist * 10.0 + 0.5); 
        
        for (int i = 0; i < 8; i++) {
            if (val == 0 && i > 1) { // Stop at 2nd digit (0.0)
                writeRegister(MAX7219_REG_DIGIT0 + i, 0x0F); // Blank
            } else {
                int digit = val % 10;
                // Add decimal point at position 1 (0-indexed) -> Digit 1
                if (i == 1) { 
                    digit |= 0x80; // Turn on DP
                }
                writeRegister(MAX7219_REG_DIGIT0 + i, digit);
                val /= 10;
            }
        }
    }

    // Show fare in cents with 2 decimal places (e.g. 12345 cents = 123.45)
    static void showFareCents(int32_t cents) {
        if (cents < 0) cents = 0;
        if (cents > 99999999) cents = 99999999;
        
        for (int i = 0; i < 8; i++) {
            if (cents == 0 && i > 2) { // Stop at 3rd digit (0.00)
                writeRegister(MAX7219_REG_DIGIT0 + i, 0x0F); // Blank
            } else {
                int digit = cents % 10;
                // Add decimal point at position 2 (0-indexed) -> between cents and whole
                if (i == 2) { 
                    digit |= 0x80; // Turn on DP
                }
                writeRegister(MAX7219_REG_DIGIT0 + i, digit);
                cents /= 10;
            }
        }
    }

private:
    static void writeRegister(byte reg, byte data) {
        digitalWrite(MAX7219_CS_PIN, LOW);
        SPI.transfer(reg);
        SPI.transfer(data);
        digitalWrite(MAX7219_CS_PIN, HIGH);
    }
};

#endif // DISPLAY_MAX7219_H
