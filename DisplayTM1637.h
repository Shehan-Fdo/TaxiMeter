#ifndef DISPLAY_TM1637_H
#define DISPLAY_TM1637_H

#include <TM1637Display.h>
#include "Config.h"

class DisplayTM1637 {
public:
    static TM1637Display display1;
    static TM1637Display display2;

    static void setup() {
        display1.setBrightness(0x0f);
        display2.setBrightness(0x0f);
    }

    // Standard number display
    static void showNumber1(int num) {
        display1.showNumberDec(num);
    }
    
    static void showNumber2(int num) {
        display2.showNumberDec(num);
    }

    // Show Time: HH:MM with flashing colon
    static void showTime(int hours, int minutes, bool colon) {
        // Format: HHMM
        int displayValue = (hours * 100) + minutes;
        // 0x40 is the center colon for some TM1637 modules (mask)
        // standard library uses 0x80 or 0x40 depending on config. 
        // For standard 4-digit clock display: 0b01000000 = 0x40
        // standard TM1637Display lib uses showNumberDecEx(num, dots, leading_zeros)
        // dots: 0x80 (Colon), 0x40 (Dot) usually. try 0x40 first.
        uint8_t dots = colon ? 0x40 : 0x00; 
        display1.showNumberDecEx(displayValue, dots, true);
    }

    // Show Date: MMDD (No Colon/Dots)
    static void showDate(int month, int day) {
        int displayValue = (month * 100) + day;
        uint8_t dots = 0x00; // No dots/colon
        display1.showNumberDecEx(displayValue, dots, true);
    }
    
    // Show Waiting Time: MM:SS on display2
    static void showWaitingTime(unsigned long seconds) {
        int minutes = seconds / 60;
        int secs = seconds % 60;
        int displayValue = (minutes * 100) + secs;
        uint8_t dots = 0x40; // Colon
        display2.showNumberDecEx(displayValue, dots, true);
    }
};

// Define static members with pin configuration
TM1637Display DisplayTM1637::display1(TM1637_1_CLK_PIN, TM1637_1_DIO_PIN);
TM1637Display DisplayTM1637::display2(TM1637_2_CLK_PIN, TM1637_2_DIO_PIN);

#endif // DISPLAY_TM1637_H
