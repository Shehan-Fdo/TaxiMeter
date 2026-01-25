#ifndef DISPLAY_TM1637_H
#define DISPLAY_TM1637_H

#include <TM1637Display.h>
#include "Config.h"

class DisplayTM1637 {
public:
    static TM1637Display display1;
    static TM1637Display display2;

    static void setup() {
        display1.setBrightness(0x02); // Reduced brightness to save power/heat
        display2.setBrightness(0x02);
    }

    // Standard number display
    static void showNumber1(int num) {
        display1.showNumberDec(num);
    }
    
    static void showNumber2(int num) {
        display2.showNumberDec(num);
    }

    // Show Time: HH:MM on Display 2
    static void showTime(int hours, int minutes, bool colon) {
        int displayValue = (hours * 100) + minutes;
        uint8_t dots = colon ? 0x40 : 0x00; 
        display2.showNumberDecEx(displayValue, dots, true);
    }

    // Show Date: MMDD on Display 2
    static void showDate(int month, int day) {
        int displayValue = (month * 100) + day;
        uint8_t dots = 0x00; 
        display2.showNumberDecEx(displayValue, dots, true);
    }
    
    // Show Fare: 0-9999 on Display 1
    static void showFare(int fare) {
        if (fare > 9999) fare = 9999;
        display1.showNumberDec(fare);
    }

    // Show Waiting Time: MM:SS on Display 2 (Optional, if we want wait time on TM1637 too?)
    // User requested Waiting Time on MAX7219. But let's keep this method available for Display 2 just in case.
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
