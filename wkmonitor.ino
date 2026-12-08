#include <DHT.h>
#include <Arduino.h>
//#include <SensirionI2cScd30.h>
#include <Wire.h>
#include "display.h"

#define BUS_CLOCK 400000
#define REFRESH_TIME 1000
#define DHT_REFRESH_TIME 2100

#define BUTTON_PIN 3
#define DHT_PIN 2

#define ANALOG_PIN_RESOLUTION 12 // 2 >> 12 - 1 = 4095

#define MIC_PIN A1
#define MIC_SAMPLE_WINDOW 50
int micMin = (1 << ANALOG_PIN_RESOLUTION) - 1;
int micMax = 0;

#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

DHT dht(DHT_PIN, DHT22);

//SensirionI2cScd30 sensor;

// refresh timers
unsigned long last = 0;
unsigned long lastDht = 0;
unsigned long lastMic = 0;

//static int16_t error;

void setup() {
    Serial.begin(115200);
    Wire.begin();

    // co2 sensor
    /*sensor.begin(Wire, SCD30_I2C_ADDR_61);
    sensor.stopPeriodicMeasurement();
    sensor.softReset();
    int8_t serial_number[32] = {0};*/
    
    // Display
    dispA.setBusClock(BUS_CLOCK);
    setupDisp(&dispA);
    setupDisp(&dispB);
    
    // Button
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    // DHT
    dht.begin();

    // Analog Read (battery and mic)
    analogReadResolution(ANALOG_PIN_RESOLUTION);

    // co2 sensor check
    /*
    error = sensor.readSerialNumber(serial_number, 32);
    if (error != NO_ERROR) {
        dispA.clearBuffer();
        dispA.setCursor(0, 0);
        dispA.print("ERROR: CO2 sensor");
        dispA.sendBuffer();
        delay(5000);
        return;
    }
    */
}

short number = 0;
float temp = 0.0f;
float humid = 0.0f;
float batV = 0.0f;
int micPeak = 0;
int micPeakDisplay = 0;

void resetMicWindow() {
    micMax = 0;
    micMin = 4095;
    lastMic = millis();
}

void loop() {
    if (millis() - lastDht >= DHT_REFRESH_TIME) {
        temp = dht.readTemperature();
        humid = dht.readHumidity();
        lastDht = millis();
        batV = analogRead(ADC_BATTERY) * 4.3f / 4095.0f;
        resetMicWindow();

    }

    int micRead = analogRead(MIC_PIN);
    if (micRead < micMin) micMin = micRead;
    if (micRead > micMax) micMax = micRead;
    if (millis() - lastMic > MIC_SAMPLE_WINDOW) {
        micPeak = max(micPeak, micMax - micMin);

        resetMicWindow();
    }
    
    // Display
    if (millis() - last < REFRESH_TIME) return;

    //last = millis();
    micPeak = max(micPeak, micMax - micMin);
    // reset min to MAX and max to MIN
    resetMicWindow();
    micPeakDisplay = micPeak;
    micPeak = 0;

    dispA.clearBuffer();
    dispA.setCursor(0, 0);
    dispA.print("Humidity");
    moveToLine(&dispA, 1);
    dispA.print(String() + humid + " %");
    moveToLine(&dispA, 2);
    dispA.print("B: " + String(batV, 2) + " V");
    dispA.sendBuffer();

    dispB.clearBuffer();
    dispB.setCursor(0, 0);
    dispB.print("Temperature");
    moveToLine(&dispB, 1);
    dispB.print(String() + temp + " C");
    moveToLine(&dispB, 2);
    dispB.print(String("Mic: ") + String(micPeakDisplay));
    dispB.sendBuffer();

    if (digitalRead(BUTTON_PIN) == LOW) {
        number += 1;
    }
    lastMic = millis();
}
