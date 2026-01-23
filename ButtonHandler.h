#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <Arduino.h>
#include "Config.h"
#include "Logger.h"

// Struct to hold state for each button
struct Button {
    int pin;
    int state;
    int lastReading;
    unsigned long lastDebounceTime;
};

class ButtonHandler {
public:
    static void setup() {
        initButton(0, BUTTON_1_PIN);
        initButton(1, BUTTON_2_PIN);
        initButton(2, BUTTON_3_PIN);
        initButton(3, BUTTON_4_PIN);
        initButton(4, BUTTON_5_PIN);
        
        Logger::log(LOG_INFO, "Input", "Buttons Initialized");
    }

    // Robust debounce checking
    static bool isPressed(int btnIndex) { // pass index 0-4 matching initialization
        if (btnIndex < 0 || btnIndex > 4) return false;
        
        Button &btn = buttons[btnIndex];
        int reading = digitalRead(btn.pin);

        if (reading != btn.lastReading) {
            btn.lastDebounceTime = millis();
        }

        bool pressed = false;
        if ((millis() - btn.lastDebounceTime) > 50) { // 50ms debounce
            if (reading != btn.state) {
                btn.state = reading;
                // Active LOW trigger
                if (btn.state == LOW) {
                    pressed = true;
                    // Log button press for diagnostics
                    String msg = "Button " + String(btnIndex + 1) + " Pressed";
                    Logger::log(LOG_INFO, "Input", msg);
                }
            }
        }

        btn.lastReading = reading;
        return pressed;
    }
    
    // Helper to map PIN to Index if needed, but Index is faster.
    // For compatibility with main code, we might need a map or just change main code to use indices.
    // Let's keep the isPressed(pin) signature for compatibility but map internally.
    static bool isPressedByPin(int pin) {
        int idx = -1;
        if (pin == BUTTON_1_PIN) idx = 0;
        else if (pin == BUTTON_2_PIN) idx = 1;
        else if (pin == BUTTON_3_PIN) idx = 2;
        else if (pin == BUTTON_4_PIN) idx = 3;
        else if (pin == BUTTON_5_PIN) idx = 4;
        
        return isPressed(idx);
    }

private:
    static Button buttons[5];

    static void initButton(int idx, int pin) {
        buttons[idx].pin = pin;
        buttons[idx].state = HIGH; // Assume pullup
        buttons[idx].lastReading = HIGH;
        buttons[idx].lastDebounceTime = 0;
        
        if (pin == BUTTON_3_PIN || pin == BUTTON_4_PIN || pin == BUTTON_5_PIN) {
             pinMode(pin, INPUT); // External pullup needed for input-only pins
        } else {
             pinMode(pin, INPUT_PULLUP);
        }
    }
};

Button ButtonHandler::buttons[5];

#endif // BUTTON_HANDLER_H
