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

    // Show distance with 1 decimal place, LEFT-ALIGNED (e.g. "23.4    ")
    static void showDistance(double dist) {
        if (dist < 0) dist = 0.0;
        if (dist > 9999999.9) dist = 9999999.9;

        // Convert to integer with 1 decimal precision (e.g. 123.4 -> 1234)
        long val = (long)(dist * 10.0 + 0.5); 
        
        // Extract digits into array (reversed order)
        int digits[8];
        int digitCount = 0;
        
        if (val == 0) {
            digits[0] = 0;  // tenths place (after decimal)
            digits[1] = 0;  // ones place (before decimal)
            digitCount = 2;
        } else {
            while (val > 0 && digitCount < 8) {
                digits[digitCount++] = val % 10;
                val /= 10;
            }
        }
        
        // Ensure at least 2 digits for "x.x" format
        if (digitCount < 2) digitCount = 2;
        
        // Write left-aligned: Start from Digit 7 (leftmost) and go down
        int writePos = 7;
        for (int i = digitCount - 1; i >= 0; i--) {
            int digit = digits[i];
            // Decimal point on the digit BEFORE the tenths place (i==1)
            // This makes the DP appear AFTER that digit, giving us "X.X" format
            if (i == 1) {
                digit |= 0x80; // Turn on DP
            }
            writeRegister(MAX7219_REG_DIGIT0 + writePos, digit);
            writePos--;
        }
        
        // Blank remaining digits on the right
        while (writePos >= 0) {
            writeRegister(MAX7219_REG_DIGIT0 + writePos, 0x0F);
            writePos--;
        }
    }

    // Show fare in cents with 1 decimal place, RIGHT-ALIGNED (e.g. "  3435.4")
    static void showFareCents(int32_t cents) {
        if (cents < 0) cents = 0;
        if (cents > 99999999) cents = 99999999;
        
        // Divide by 10 to get 1 decimal instead of 2 (e.g. 12345 cents -> 1234.5)
        long val = (cents + 5) / 10; // Round to nearest 0.1
        
        // Right-aligned: Write from Digit 0 upward
        for (int i = 0; i < 8; i++) {
            if (val == 0 && i > 1) { // Stop after showing at least "0.0"
                writeRegister(MAX7219_REG_DIGIT0 + i, 0x0F); // Blank
            } else {
                int digit = val % 10;
                // Decimal point at position 1
                if (i == 1) { 
                    digit |= 0x80; // Turn on DP
                }
                writeRegister(MAX7219_REG_DIGIT0 + i, digit);
                val /= 10;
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
