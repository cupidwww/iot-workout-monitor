#include <DHT.h>
#include <Arduino.h>
#include <SensirionI2cScd30.h>
#include <Wire.h>

#include "display.h"
#include "task.h"

#define BUS_CLOCK 400000
#define REFRESH_TIME 500
#define DHT_REFRESH_TIME 2100
#define CO2_REFRESH_TIME 5000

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

bool isTimeToRun(Task *task) {
    return (millis() - task->lastExec) >= task->period;
}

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
    co2HasSample = true;
    lastCo2 = millis();
}

void dhtTask() {
    temp = dht.readTemperature();
    humid = dht.readHumidity();
    lastDht = millis();
    // update battery, reduce func call
    batV = analogRead(ADC_BATTERY) * 4.3f / 4095.0f;        
    resetMicWindow();
}

void micTask() {
    int micRead = analogRead(MIC_PIN);
    if (micRead < micMin) micMin = micRead;
    if (micRead > micMax) micMax = micRead;
    if (millis() - lastMic > MIC_SAMPLE_WINDOW) {
        micPeak = max(micPeak, micMax - micMin);
        resetMicWindow();
    }
}

void displayTask() {
    // before display
    last = millis();
    // mic context
    micPeak = max(micPeak, micMax - micMin);
    resetMicWindow();
    micPeakDisplay = micPeak;
    micPeak = 0;

    // now display
    dispA.clearBuffer();
    dispA.setCursor(0, 0);
    dispA.print("Humidity");
    moveToLine(&dispA, 1);
    dispA.print(String() + humid + " %");
    moveToLine(&dispA, 2);
    dispA.print("B: " + String(batV, 2) + " V");
    
    moveToLine(&dispA, 3);
    dispA.print(String("Mic: ") + String(micPeakDisplay));

    dispA.sendBuffer();

    dispB.clearBuffer();
    dispB.setCursor(0, 0);
    dispB.print("Temperature");
    moveToLine(&dispB, 1);
    dispB.print(String() + temp + " C");
    if (co2HasSample) {
        moveToLine(&dispB, 2);
        dispB.print(String("CO2: ") + String(co2, 2));
        //co2HasSample = false;
    } else {
        moveToLine(&dispB, 2);
        dispB.print("CO2: Measuring...");
    }
    dispB.sendBuffer();

    // after display task
    // context update
    if (digitalRead(BUTTON_PIN) == LOW) {
        number += 1;
    }
    lastMic = millis();
}

Task taskList[] = {
    { micTask, 0, 0},
    { dhtTask, DHT_REFRESH_TIME, 0 },
    { readCo2, CO2_REFRESH_TIME, 0 },
    { displayTask, REFRESH_TIME, 0 }
};

void loop() {
    for (Task &task : taskList) {
        if (isTimeToRun(&task)) {
            task.exec();
            task.lastExec = millis();
        }
    }
}
