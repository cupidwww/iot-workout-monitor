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
DateTime endDt;
float micAvg = 0.0f;
unsigned long lastBeat = 0;
bool beat = false; // disp A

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
        accumulate(&effort);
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

void detectBeat(int p2p) {
    if (p2p > micAvg * BEAT_RATIO && p2p > BEAT_MIN_P2P && millis() - lastBeat > BEAT_MIN_INTERVAL) {
        beat = true;
        lastBeat = millis();
    }
    micAvg += (p2p - micAvg) * BEAT_AVG_ALPHA;
}

void micTask() {
    int micRead = analogRead(MIC_PIN);
    if (micRead < micMin) micMin = micRead;
    if (micRead > micMax) micMax = micRead;
    if (millis() - lastMic > MIC_SAMPLE_WINDOW) {
        micPeak = max(micPeak, micMax - micMin);
        detectBeat(micMax - micMin);
        resetMicWindow();
    }

    // avoid clicking events too fast
    if (digitalRead(BUTTON_PIN) == LOW && (millis() - lastBtnPressed) >= 500) {
        nextCtx(); // update display context
        if (ctx == CTX_STARTED) {
            startEffort(&effort);
            resetCurve(&co2Curve, CO2_CURVE_SPAN);
        } else if (ctx == CTX_ENDED) {
            endEffort(&effort);
            getDateTime(&endDt);
        }
        lastBtnPressed = millis();
    }
}

void displayATask() {
    // before display
    last = millis();
    // mic context
    micPeak = max(micPeak, micMax - micMin);
    resetMicWindow();
    micPeakDisplay = micPeak;
    micPeak = 0;

    DispCtx *da = &dispACtx;
    float metsAvg;
    clear(da);
    switch (ctx) {
    case CTX_IDLE:
        printLine(da, String("T: ") + String(co2_temp, 0) + " C  H: " + String(co2_humid, 0) + " %");
        if (co2HasSample) {
            printLine(da, String("CO2: ") + String(co2, 0) + " ppm");
        } else {
            printLine(da, "CO2: Measuring...");
        }
        printLine(da, "Mic: connected");
        break;
    case CTX_STARTED:
        printLine(da, String("CO2: ") + String(co2, 0) + " ppm");
        printLine(da, String("Kcal: ") + String(effort.kcal, 1));
        drawCurve(da, &co2Curve, da->currentLine * da->fontMaxHeight + 2 + CURVE_GAP, H - 1, beat ? CURVE_BOLD : 0);
        break;
    case CTX_ENDED:
        printLine(da, formatDateNum(&endDt) + " " + formatTime(&endDt));
        printLine(da, String("Kcal: ") + String(effort.kcal, 1));
        metsAvg = effort.metsCount > 0 ? effort.metsSum / effort.metsCount : 0;
        printLine(da, String("METs avg: ") + (effort.metsCount > 0 ? String(metsAvg, 1) : String("--")));
        break;
    }
    send(da);
    beat = false;

    // after display task
    // context update
    lastMic = millis();
}

void displayBTask() {
    resetMicWindow();

    DispCtx *db = &dispBCtx;
    DateTime dt;
    int8_t textTop;
    clear(db);
    switch (ctx) {
    case CTX_IDLE:
        getDateTime(&dt);
        roundFrame(db, IDLE_FRAME_MARGIN, FRAME_RADIUS);
        textTop = (H - 2 * db->fontMaxHeight - LINE_GAP) / 2;
        printCenter(db, textTop, formatTime(&dt));
        printCenter(db, textTop + db->fontMaxHeight + LINE_GAP, formatDate(&dt));
        break;
    case CTX_STARTED:
        printCenter(db, 2, "EXERCISING");
        printCenter(db, 2 + db->fontMaxHeight + LINE_GAP, formatElapsed(millis() - effort.startTime));
        printCenter(db, H - db->fontMaxHeight, String("METs: ") + (effort.hasGen ? String(effort.mets, 1) : String("--")));
        break;
    case CTX_ENDED:
        printCenter(db, 2, "SESSION ENDED");
        textTop = 2 + db->fontMaxHeight + LINE_GAP;
        printBoxed(db, textTop + (H - textTop - db->fontMaxHeight - 2 * BOX_PADDING) / 2, formatElapsed(effort.endTime - effort.startTime), BOX_PADDING, FRAME_RADIUS);
        break;
    }
    send(db);
    lastMic = millis();
}

Task taskList[] = {
    { micTask, 0, 0 },
    { dhtTask, DHT_REFRESH_TIME, 0 },
    { readCo2, CO2_REFRESH_TIME, 0 },
    { displayATask, REFRESH_TIME_A, 0 },
    { displayBTask, REFRESH_TIME_B, 0 }
};

void loop() {
    for (Task &task : taskList) {
        if (isTimeToRun(&task)) {
            task.exec();
            task.lastExec = millis();
        }
    }
}
