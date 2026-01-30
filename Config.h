#ifndef CONFIG_H
#define CONFIG_H

// --- Pins ---
#define RTC_SDA_PIN 21
#define RTC_SCL_PIN 22

#define GPS_RX_PIN 16 
#define GPS_TX_PIN 17 

#define MAX7219_DIN_PIN 23
#define MAX7219_CS_PIN  5
#define MAX7219_CLK_PIN 18

#define TM1637_1_CLK_PIN 25
#define TM1637_1_DIO_PIN 26

#define TM1637_2_CLK_PIN 27
#define TM1637_2_DIO_PIN 14

#define BUTTON_1_PIN 32
#define BUTTON_2_PIN 33
#define BUTTON_3_PIN 34 
#define BUTTON_4_PIN 35 
#define BUTTON_5_PIN 39 

// --- LED Pins ---
#define LED_RED_PIN   12   // Hire status: OFF when hired
#define LED_GREEN_PIN 4  // Hire status: ON when hired
#define LED_BLUE_PIN  13  // GPS status: ON when GPS has fix

// --- SoftAP Config ---
#define AP_SSID "TaxiMeter_Setup"
#define AP_PASS "12345678"

#endif // CONFIG_H
