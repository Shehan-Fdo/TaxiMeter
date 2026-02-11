// Esp32 Taxi Meter Config File

#ifndef CONFIG_H
#define CONFIG_H

// --- Pins (ESP32-S3 N16R8 Safe) ---
// I2C (RTC)
#define RTC_SDA_PIN 8
#define RTC_SCL_PIN 9

// GPS (UART1)
#define GPS_RX_PIN 17 
#define GPS_TX_PIN 18 

// MAX7219 #1 (Fare Display) - SEPARATE PINS
#define MAX7219_FARE_DIN_PIN 11  
#define MAX7219_FARE_CLK_PIN 12 
#define MAX7219_FARE_CS_PIN  10

// MAX7219 #2 (Info Display) - SEPARATE PINS
#define MAX7219_INFO_DIN_PIN 48 
#define MAX7219_INFO_CLK_PIN 47
#define MAX7219_INFO_CS_PIN  13

// TM1637 (Time/Date)
#define TM1637_CLK_PIN 14
#define TM1637_DIO_PIN 21

// Buttons
#define BUTTON_1_PIN 4
#define BUTTON_2_PIN 5
#define BUTTON_3_PIN 6 
#define BUTTON_4_PIN 7 
#define BUTTON_5_PIN 15 

// --- LED Pins ---
#define LED_RED_PIN   41   // Hire status: OFF when hired
#define LED_GREEN_PIN 40   // Hire status: ON when hired
#define LED_BLUE_PIN  42   // GPS status: ON when GPS has fix

// --- SoftAP Config ---
#define AP_SSID "TaxiMeter_Setup"
#define AP_PASS "12345678"

#endif // CONFIG_H
