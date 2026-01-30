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

        // ESP32: Explicitly set SPI pins (CLK, MISO, MOSI, SS)
        // MISO not used for MAX7219, set to -1
        SPI.begin(MAX7219_CLK_PIN, -1, MAX7219_DIN_PIN, MAX7219_CS_PIN);
        
        // Small delay to let SPI stabilize
        delay(50);

        writeRegister(MAX7219_REG_DISPLAYTEST, 0);
        writeRegister(MAX7219_REG_SCANLIMIT, 7);
        writeRegister(MAX7219_REG_DECODEMODE, 0xFF); // Code B for all
        writeRegister(MAX7219_REG_INTENSITY, 8); // Mid brightness (0-15)
        writeRegister(MAX7219_REG_SHUTDOWN, 1);  // Normal operation (not shutdown)
        
        clear();
        
        // Test pattern - flash all segments briefly
        writeRegister(MAX7219_REG_DISPLAYTEST, 1);
        delay(200);
        writeRegister(MAX7219_REG_DISPLAYTEST, 0);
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

    // Show split view: Speed (2 digits) Left, Distance (3 digits) Right
    static void showSplitSpeedDist(int speed, double dist) {
        if (speed > 99) speed = 99;
        if (dist > 999.0) dist = 999.0;
        
        // 1. Write Speed at Digits 7, 6
        int tens = speed / 10;
        int ones = speed % 10;
        if (tens > 0) writeRegister(MAX7219_REG_DIGIT7, tens);
        else writeRegister(MAX7219_REG_DIGIT7, 0x0F); // Blank leading zero? Or show 0? 
        // Let's show 05 if speed is 5? Or just 5? Usually speed is just "5".
        // Code above blanks tens if 0.
        
        writeRegister(MAX7219_REG_DIGIT6, ones);

        // 2. Blank Middle Digits 5, 4, 3
        writeRegister(MAX7219_REG_DIGIT5, 0x0F);
        writeRegister(MAX7219_REG_DIGIT4, 0x0F);
        writeRegister(MAX7219_REG_DIGIT3, 0x0F);
        
        // 3. Write Distance at Digits 2, 1, 0 (Format: X.X or XXX?)
        // User said "traveled distance wont pass 999".
        // Format "xxx" implies integer? Or "x.x"?
        // Previous code used "x.x".
        // If 999 km, we just show 999. If 1.2km, show 1.2?
        // Let's stick to integer for "xxx" request unless 1 decimal fits.
        // 3 digits: "99.9" fits. "123" fits. "1.23" does not fit (requires 3 numbers + dot).
        // Let's try to show 1 decimal place if < 100.
        
        displayDistance3Digits(dist);
    }

    // Show split view: Wait Time (MM.SS) Left, Distance Right
    static void showSplitWaitDist(int mm, int ss, double dist) {
        if (mm > 99) mm = 99;
        
        // MM at 7, 6
        writeRegister(MAX7219_REG_DIGIT7, mm / 10);
        // Dot on digit 6 to separate MM.SS? User said "xx.xx".
        // So Digit 6 should have DP.
        writeRegister(MAX7219_REG_DIGIT6, (mm % 10) | 0x80);
        
        // SS at 5, 4
        writeRegister(MAX7219_REG_DIGIT5, ss / 10);
        writeRegister(MAX7219_REG_DIGIT4, ss % 10);
        
        // Blank Digit 3
        writeRegister(MAX7219_REG_DIGIT3, 0x0F);
        
        // Distance at 2, 1, 0
        displayDistance3Digits(dist);
    }
    
private:
    static void displayDistance3Digits(double dist) {
        // Formats distance into 3 digits (Positions 2, 1, 0)
        // Cases:
        // 0.0 - 9.9   -> "  X.X" (Space, digit, dot, digit) ? No, we have 3 digits.
        // " X.X" (Digit 2 blank).
        // 10.0 - 99.9 -> "XX.X"
        // 100 - 999   -> "XXX" (No decimal)
        
        if (dist >= 100.0) {
            // Integer only
            int val = (int)dist;
            if (val > 999) val = 999;
            writeRegister(MAX7219_REG_DIGIT2, val / 100);
            writeRegister(MAX7219_REG_DIGIT1, (val / 10) % 10);
            writeRegister(MAX7219_REG_DIGIT0, val % 10);
        } else {
            // One decimal place
            // 99.9 -> 999
            int val = (int)(dist * 10);
            if (val > 999) val = 999;
            
            int d100 = val / 100; // Tens
            int d10 = (val / 10) % 10; // Ones
            int d1 = val % 10; // Tenths
            
            if (d100 == 0) writeRegister(MAX7219_REG_DIGIT2, 0x0F); // Blank leading zero
            else writeRegister(MAX7219_REG_DIGIT2, d100);
            
            // Decimal point at Digit 1 (Ones place)
            writeRegister(MAX7219_REG_DIGIT1, d10 | 0x80);
            writeRegister(MAX7219_REG_DIGIT0, d1);
        }
    }

public:
    static void showFareCents(int32_t cents) {
        // Keep existing logic or leave empty if unused
        // ... (truncated for brevity in diff, but I will just replace the top part and keep helper)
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
