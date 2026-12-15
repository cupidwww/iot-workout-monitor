#ifndef EFFORT_H
#define EFFORT_H

#include <Arduino.h>
#include "predefined.h"

struct Co2Sample {
    unsigned long t; // millis
    float ppm;
};

struct Effort {
    Co2Sample samples[CO2_BUF_SIZE];
    int8_t head; // next write index
    int8_t count;
    bool hasGen; // false until enough samples
    float co2Gen; // G, L/min
    float mets;
    float kcal;
    float metsSum;
    int16_t metsCount;
    unsigned long startTime;
    unsigned long endTime;
    unsigned long lastKcalTime;
};

// linear regression over the last CO2_WINDOW, ppm/s
bool co2Slope(Effort *e, float *slope, float *meanPpm) {
    Co2Sample *latest = &e->samples[(e->head + CO2_BUF_SIZE - 1) % CO2_BUF_SIZE];
    int8_t n = 0;
    float sumX = 0, sumY = 0;
    for (int8_t i = 1; i <= e->count; ++i) {
        Co2Sample *s = &e->samples[(e->head + CO2_BUF_SIZE - i) % CO2_BUF_SIZE];
        if (latest->t - s->t > CO2_WINDOW) break;
        sumX += (float)(latest->t - s->t) / -1000.0f;
        sumY += s->ppm;
        n++;
    }
    if (n < CO2_MIN_SAMPLES) return false;
    float meanX = sumX / n;
    *meanPpm = sumY / n;
    float sxy = 0, sxx = 0;
    for (int8_t i = 1; i <= n; ++i) {
        Co2Sample *s = &e->samples[(e->head + CO2_BUF_SIZE - i) % CO2_BUF_SIZE];
        float dx = (float)(latest->t - s->t) / -1000.0f - meanX;
        sxy += dx * (s->ppm - *meanPpm);
        sxx += dx * dx;
    }
    if (sxx == 0) return false;
    *slope = sxy / sxx;
    return true;
}

void pushCo2(Effort *e, float ppm) {
    e->samples[e->head] = { millis(), ppm };
    e->head = (e->head + 1) % CO2_BUF_SIZE;
    if (e->count < CO2_BUF_SIZE) e->count++;

    float slope, meanPpm;
    e->hasGen = co2Slope(e, &slope, &meanPpm);
    if (!e->hasGen) return;
    // G = V * dC/dt + Q * (C - C_out), ppm -> fraction, m^3/s -> L/min
    float gen = ROOM_VOLUME * slope + AIR_CHANGE_RATE * ROOM_VOLUME * (meanPpm - CO2_OUTDOOR);
    e->co2Gen = max(gen * 1e-6f * 60000.0f, 0.0f);
    e->mets = e->co2Gen / G_REST;
}

void startEffort(Effort *e) {
    e->kcal = 0;
    e->metsSum = 0;
    e->metsCount = 0;
    e->startTime = millis();
    e->lastKcalTime = e->startTime;
}

void endEffort(Effort *e) {
    e->endTime = millis();
}

// kcal and METs average over the session
void accumulate(Effort *e) {
    unsigned long now = millis();
    if (e->hasGen) {
        // O2 = VCO2 / RER, kcal/min = 4.9 * O2
        e->kcal += KCAL_PER_L_O2 * e->co2Gen / RER * (now - e->lastKcalTime) / 60000.0f;
        e->metsSum += e->mets;
        e->metsCount++;
    }
    e->lastKcalTime = now;
}

#endif // EFFORT_H
