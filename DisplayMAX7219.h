#ifndef DISPLAY_MAX7219_H
#define DISPLAY_MAX7219_H

#include <Arduino.h>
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

// Raw Segment Definitions (User Hardware Custom Map)
// Bit 7: DP
// Bit 6: A
// Bit 5: B
// Bit 4: C
// Bit 3: D
// Bit 2: E
// Bit 1: F
// Bit 0: G
//
// 0: A+B+C+D+E+F    = 01111110 = 0x7E
// 1: B+C            = 00110000 = 0x30
// 2: A+B+D+E+G      = 01101101 = 0x6D
// 3: A+B+C+D+G      = 01111001 = 0x79
// 4: B+C+F+G        = 00110011 = 0x33
// 5: A+C+D+F+G      = 01011011 = 0x5B
// 6: A+C+D+E+F+G    = 01011111 = 0x5F
// 7: A+B+C          = 01110000 = 0x70
// 8: All            = 01111111 = 0x7F
// 9: A+B+C+D+F+G    = 01111011 = 0x7B

const uint8_t DIGIT_MAP[] = {
    0x7E, // 0
    0x30, // 1
    0x6D, // 2
    0x79, // 3
    0x33, // 4
    0x5B, // 5
    0x5F, // 6
    0x70, // 7
    0x7F, // 8
    0x7B  // 9
};

#define SEG_OFF 0x00
// DP is Bit 7 (0x80) - matches
#define SEG_DP  0x80
// Minus is G only -> Bit 0
#define SEG_MINUS 0x01

class DisplayMAX7219 {
public:
    static SPIClass *fareSPI;
    static SPIClass *infoSPI;

    static void setup() {
        Serial.println("[MAX7219] Initializing Hardware SPI (Raw Segment Mode)...");

        // Setup Pins
        pinMode(MAX7219_FARE_CS_PIN, OUTPUT);
        digitalWrite(MAX7219_FARE_CS_PIN, HIGH);
        
        pinMode(MAX7219_INFO_CS_PIN, OUTPUT);
        digitalWrite(MAX7219_INFO_CS_PIN, HIGH);

        // Initialize SPI Instances exactly like user example
        // Fare = HSPI (MAX1_CS_PIN 10)
        fareSPI = new SPIClass(HSPI);
        fareSPI->begin(MAX7219_FARE_CLK_PIN, -1, MAX7219_FARE_DIN_PIN, MAX7219_FARE_CS_PIN);
        
        // Info = FSPI (MAX2_CS_PIN 13)
        infoSPI = new SPIClass(FSPI);
        infoSPI->begin(MAX7219_INFO_CLK_PIN, -1, MAX7219_INFO_DIN_PIN, MAX7219_INFO_CS_PIN);

        delay(100);

        // Initialize Displays
        initDisplay(fareSPI, MAX7219_FARE_CS_PIN, "FARE Display (HSPI)");
        initDisplay(infoSPI, MAX7219_INFO_CS_PIN, "INFO Display (FSPI)");
        
        clear();
        
        Serial.println("[MAX7219] Setup Complete");
    }

    static void setIntensity(byte intensity) {
        if (intensity > 15) intensity = 15;
        writeRegister(fareSPI, MAX7219_FARE_CS_PIN, MAX7219_REG_INTENSITY, intensity);
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_INTENSITY, intensity);
    }

    static void clear() {
        // Clear all digits (Raw mode: send 0x00)
        for (int i = 0; i < 8; i++) {
            writeRegister(fareSPI, MAX7219_FARE_CS_PIN, MAX7219_REG_DIGIT0 + i, SEG_OFF);
            writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT0 + i, SEG_OFF);
        }
    }

    // Show Fare (Integer only) on Display 1
    static void showFare(long fare) {
        if (fare > 99999999) fare = 99999999;
        
        // No need to set Decode Mode every time, it's set to 0 in init
        
        if (fare == 0) {
             // Show "0" on rightmost digit
             for (int i=1; i<8; i++) writeRegister(fareSPI, MAX7219_FARE_CS_PIN, MAX7219_REG_DIGIT0 + i, SEG_OFF);
             writeRegister(fareSPI, MAX7219_FARE_CS_PIN, MAX7219_REG_DIGIT0, DIGIT_MAP[0]);
             return;
        }

        long val = fare;
        for (int i = 0; i < 8; i++) {
            if (val == 0 && i > 0) {
                 // Leading zeroes blanking
                 writeRegister(fareSPI, MAX7219_FARE_CS_PIN, MAX7219_REG_DIGIT0 + i, SEG_OFF);
            } else {
                 int digit = val % 10;
                 writeRegister(fareSPI, MAX7219_FARE_CS_PIN, MAX7219_REG_DIGIT0 + i, DIGIT_MAP[digit]);
                 val /= 10;
            }
        }
    }
    
    static void showNumber(long number) {
        showFare(number); 
    }

    // TARGETS INFO DISPLAY (infoSPI)
    static void showDistance(double dist) {
        displayDistance3Digits(dist);
    }

    static void showSplitSpeedDist(int speed, double dist) {
        // Speed on Digits 7,6. Dist on 2,1,0.
        // Blank unused digits 5,4,3.

        if (speed > 99) speed = 99;
        
        int tens = speed / 10;
        int ones = speed % 10;
        
        if (tens > 0) writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT7, DIGIT_MAP[tens]);
        else writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT7, SEG_OFF);
        
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT6, DIGIT_MAP[ones]);

        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT5, SEG_OFF);
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT4, SEG_OFF);
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT3, SEG_OFF);
        
        displayDistance3Digits(dist);
    }

    static void showSplitWaitDist(int mm, int ss, double dist) {
        // MM:SS on digits 7,6 : 5,4
        // DP on mm ones digit (Digit 6) to separate MM.SS

        if (mm > 99) mm = 99;
        if (ss > 99) ss = 59; // Safety
        
        // MM
        if (mm/10 > 0 || mm == 0) writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT7, DIGIT_MAP[mm/10]); 
        else writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT7, SEG_OFF); 
        
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT6, DIGIT_MAP[mm%10] | SEG_DP); // Add DP for colon

        // SS
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT5, DIGIT_MAP[ss/10]);
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT4, DIGIT_MAP[ss%10]);
        
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT3, SEG_OFF);
        
        displayDistance3Digits(dist);
    }

    static void showPaused(double dist) {
        // "OFF" on 7,6,5
        // 'O' (0) -> 0x7E
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT7, DIGIT_MAP[0]); 
        // 'F' -> A(6)+E(2)+F(1)+G(0) = 0x47
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT6, 0x47); // F
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT5, 0x47); // F

        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT4, SEG_OFF); 
        writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT3, SEG_OFF); 

        displayDistance3Digits(dist);
    }
    
private:
    static void initDisplay(SPIClass *spi, int cs, String name) {
        Serial.print("Initializing "); Serial.println(name);
        
        // 1. Display Test ON
        Serial.println("  - Display test ON");
        writeRegister(spi, cs, MAX7219_REG_DISPLAYTEST, 0x01); 
        delay(1000); // Wait 1 second to verify hardware blink
        
        // 2. Display Test OFF
        Serial.println("  - Display test OFF");
        writeRegister(spi, cs, MAX7219_REG_DISPLAYTEST, 0x00);
        
        // 3. Wake Up
        Serial.println("  - Shutdown OFF (Wake up)");
        writeRegister(spi, cs, MAX7219_REG_SHUTDOWN, 0x01);
        
        // 4. Scan Limit 0-7
        Serial.println("  - Scan limit: 8 digits");
        writeRegister(spi, cs, MAX7219_REG_SCANLIMIT, 0x07);
        
        // 5. No Decode Mode
        Serial.println("  - Decode mode: NONE");
        writeRegister(spi, cs, MAX7219_REG_DECODEMODE, 0x00);
        
        // 6. Max Intensity
        Serial.println("  - Intensity: MAX");
        writeRegister(spi, cs, MAX7219_REG_INTENSITY, 0x0F);
        
        // Clear ram
        for (int i = 0; i < 8; i++) {
            writeRegister(spi, cs, MAX7219_REG_DIGIT0 + i, SEG_OFF);
        }
        
        Serial.println("  - Done");
    }

    static void testDisplay(SPIClass *spi, int cs) {
        writeRegister(spi, cs, MAX7219_REG_DISPLAYTEST, 0x01);
        delay(300);
        writeRegister(spi, cs, MAX7219_REG_DISPLAYTEST, 0x00);
    }

    static void displayDistance3Digits(double dist) {
        // Display on Digits 2,1,0
        if (dist >= 100.0) {
            int val = (int)dist;
            if (val > 999) val = 999;
            writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT2, DIGIT_MAP[val / 100]);
            writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT1, DIGIT_MAP[(val / 10) % 10]);
            writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT0, DIGIT_MAP[val % 10]);
        } else {
            // XX.X format
            int val = (int)(dist * 10);
            if (val > 999) val = 999;
            int d100 = val / 100; // Tens
            int d10 = (val / 10) % 10; // Ones (needs DP)
            int d1 = val % 10; // Tenths
            
            if (d100 == 0) writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT2, SEG_OFF);
            else writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT2, DIGIT_MAP[d100]);
            
            writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT1, DIGIT_MAP[d10] | SEG_DP); // Add DP
            writeRegister(infoSPI, MAX7219_INFO_CS_PIN, MAX7219_REG_DIGIT0, DIGIT_MAP[d1]);
        }
    }

    static void writeRegister(SPIClass *spi, int cs, byte reg, byte data) {
        // Use 100kHz for reliability as per user request
        spi->beginTransaction(SPISettings(100000, MSBFIRST, SPI_MODE0));
        
        digitalWrite(cs, LOW);
        delayMicroseconds(1); // Added delay for reliability
        
        spi->transfer(reg);
        spi->transfer(data);
        
        delayMicroseconds(1);
        digitalWrite(cs, HIGH);
        delayMicroseconds(1);
        
        spi->endTransaction();
    }
    
public:
    static void showFareCents(int32_t cents) {
         // Placeholder
    }
};

// Define static members
SPIClass *DisplayMAX7219::fareSPI = nullptr;
SPIClass *DisplayMAX7219::infoSPI = nullptr;

#endif // DISPLAY_MAX7219_H
