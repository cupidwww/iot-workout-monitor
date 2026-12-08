#include <DHT.h>
#include <Arduino.h>
#include <SensirionI2cScd30.h>
#include <Wire.h>
#include "display.h"

#define BUS_CLOCK 400000
#define REFRESH_TIME 500
#define DHT_REFRESH_TIME 2100

#define BUTTON_PIN 3
#define DHT_PIN 2

#define ANALOG_PIN_RESOLUTION 12 // 2 >> 12 - 1 = 4095

#define MIC_PIN A1
#define MIC_SAMPLE_WINDOW 25
int micMin = (1 << ANALOG_PIN_RESOLUTION) - 1;
int micMax = 0;

// Definition guard from Sensirion SCD30 driver's repo
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

DHT dht(DHT_PIN, DHT22);

SensirionI2cScd30 scd30;

// refresh timers
unsigned long last = 0;
unsigned long lastDht = 0;
unsigned long lastMic = 0;
unsigned long lastCo2 = 0;

//static int16_t error;

void setup() {
    Serial.begin(115200);
    Wire.begin();

    // Display
    dispA.setBusClock(BUS_CLOCK);
    setupDisp(&dispA);
    setupDisp(&dispB);
    
    // co2 sensor
    scd30.begin(Wire, SCD30_I2C_ADDR_61);
    scd30.stopPeriodicMeasurement();
    scd30.softReset();
    scd30.setMeasurementInterval(2);
    if (scd30.startPeriodicMeasurement(0) != 0) {
        dispA.clearBuffer();
        dispA.setCursor(0, 0);
        dispA.print("CO2 sensor ERROR");
        dispA.sendBuffer();
        delay(5000);
    }
    lastCo2 = millis();

    // Button
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    // DHT
    dht.begin();

    // Analog Read (battery and mic)
    analogReadResolution(ANALOG_PIN_RESOLUTION);
}

short number = 0;
float temp = 0.0f;
float humid = 0.0f;
float batV = 0.0f;
int micPeak = 0;
int micPeakDisplay = 0;
float co2, co2_temp, co2_humid;
bool co2HasSample = false;

void resetMicWindow() {
    micMax = 0;
    micMin = (1 << ANALOG_PIN_RESOLUTION) - 1;
    lastMic = millis();
}

void readCo2() {
    uint16_t ready = 0;
    if (scd30.getDataReady(ready) != 0 || !ready) {
        return;
    }
    float rc, rt, rh;
    if (scd30.readMeasurementData(rc, rt, rh) != 0) {
        return;
    }
    co2 = rc;
    co2_temp = rt;
    co2_humid = rh;
    lastCo2 = millis();
    co2HasSample = true;
}

void loop() {
    if (millis() - lastDht >= DHT_REFRESH_TIME) {
        temp = dht.readTemperature();
        humid = dht.readHumidity();
        lastDht = millis();
        batV = analogRead(ADC_BATTERY) * 4.3f / 4095.0f;
        // resetMicWindow();
    }
    if (millis() - lastCo2 >= 5000) {
        readCo2();
        lastCo2 = millis();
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

    last = millis();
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
    if (co2HasSample) {
        moveToLine(&dispA, 3);
        dispA.print(String("CO2:") + String(co2, 2));
        //co2HasSample = false;
    }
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
