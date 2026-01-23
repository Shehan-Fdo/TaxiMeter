#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <Arduino.h>
#include "Config.h"

class ButtonHandler {
public:
    static void setup() {
        pinMode(BUTTON_1_PIN, INPUT_PULLUP);
        pinMode(BUTTON_2_PIN, INPUT_PULLUP);
        pinMode(BUTTON_3_PIN, INPUT); // Handled via external pullup maybe, or just INPUT
        pinMode(BUTTON_4_PIN, INPUT);
        pinMode(BUTTON_5_PIN, INPUT);
    }

    static bool isPressed(int buttonPin) {
        return digitalRead(buttonPin) == LOW; // Assuming active low
    }
};

#endif // BUTTON_HANDLER_H
