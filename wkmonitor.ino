#include <DHT.h>
#include <Arduino.h>
#include <SensirionI2cScd30.h>
#include <Wire.h>

#include "display.h"
#include "task.h"
#include "predefined.h"
#include "datetime.h"
#include "effort.h"

int micMin = (1 << ANALOG_PIN_RESOLUTION) - 1;
int micMax = 0;

DHT dht(DHT_PIN, DHT22);

SensirionI2cScd30 scd30;

// refresh timers
unsigned long last = 0;
unsigned long lastDht = 0;
unsigned long lastMic = 0;
unsigned long lastCo2 = 0;
unsigned long lastBtnPressed = 0;

short number = 0;
float temp = 0.0f;
float humid = 0.0f;
float batV = 0.0f;
int micPeak = 0;
int micPeakDisplay = 0;
float co2, co2_temp, co2_humid;
bool co2HasSample = false;
float co2Record, co2Rate;
Effort effort;
CurveBuf co2Curve;

bool isTimeToRun(Task *task) {
    return (millis() - task->lastExec) >= task->period;
}

//static int16_t error;

void setup() {
    Serial.begin(115200);
    Wire.begin();

    // Display
    dispA.setBusClock(BUS_CLOCK);
    setupDisp(&dispACtx);
    setupDisp(&dispBCtx);
    setupClock();
    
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
    co2Record = co2;
    co2 = rc;
    co2Rate = (co2 - co2Record) / 2.5;
    co2_temp = rt;
    co2_humid = rh;
    co2HasSample = true;
    lastCo2 = millis();
    pushCo2(&effort, co2);
    if (ctx == CTX_STARTED) {
        addKcal(&effort);
        pushCurve(&co2Curve, co2);
    }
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

    // avoid clicking events too fast
    if (digitalRead(BUTTON_PIN) == LOW && (millis() - lastBtnPressed) >= 500) {
        nextCtx(); // update display context
        if (ctx == CTX_STARTED) {
            startEffort(&effort);
            resetCurve(&co2Curve, CO2_CURVE_SPAN);
        }
        lastBtnPressed = millis();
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

    DispCtx *da = &dispACtx;
    DispCtx *db = &dispBCtx;
    DateTime dt;
    int8_t textTop;
    switch (ctx) {
    case CTX_IDLE:
        clear(da);
        printLine(da, String("T: ") + String(co2_temp, 0) + " C  H: " + String(co2_humid, 0) + " %");
        if (co2HasSample) {
            printLine(da, String("CO2: ") + String(co2, 0) + " ppm");
        } else {
            printLine(da, "CO2: Measuring...");
        }
        printLine(da, "Mic: connected");
        send(da);

        getDateTime(&dt);
        clear(db);
        roundFrame(db, IDLE_FRAME_MARGIN, IDLE_FRAME_RADIUS);
        textTop = (H - 2 * db->fontMaxHeight - LINE_GAP) / 2;
        printCenter(db, textTop, formatTime(&dt));
        printCenter(db, textTop + db->fontMaxHeight + LINE_GAP, formatDate(&dt));
        send(db);
        break;
    case CTX_STARTED:
        clear(da);
        printLine(da, String("CO2: ") + String(co2, 0) + " ppm");
        printLine(da, String("Kcal: ") + String(effort.kcal, 1));
        drawCurve(da, &co2Curve, da->currentLine * da->fontMaxHeight + 2 + CURVE_GAP, H - 1);
        send(da);

        clear(db);
        printCenter(db, 2, "EXERCISING");
        printCenter(db, 2 + db->fontMaxHeight + LINE_GAP, formatElapsed(millis() - effort.startTime));
        setFont(db, FONT_SMALL);
        printCenter(db, H - db->fontMaxHeight, String("Estimated Effort (METs): ") + (effort.hasGen ? String(effort.mets, 1) : String("--")));
        setFont(db, FONT_NORMAL);
        send(db);
        break;
    case CTX_ENDED:
        break;
    }

    // after display task
    // context update
    lastMic = millis();
}

Task taskList[] = {
    { micTask, 0, 0 },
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
