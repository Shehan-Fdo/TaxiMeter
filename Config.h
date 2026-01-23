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

// --- SoftAP Config ---
#define AP_SSID "TaxiMeter_Setup"
#define AP_PASS "12345678"

// --- Global Variables for Fare (Extern) ---
extern float initialFare;      // Cost for 1st KM
extern float additionalFare;   // Cost per subsequent KM
extern float waitingRatePerMin; // Cost per minute of waiting
extern int timezoneOffsetMinutes; // Timezone offset in minutes
extern bool use12HourFormat;   // 12 or 24 hour display

// --- Live Activity Stats (Updated by TaxiMeter) ---
extern float liveWaitingCharges;
extern uint32_t liveWaitingSeconds;
extern bool liveIsWaiting;

#endif // CONFIG_H
