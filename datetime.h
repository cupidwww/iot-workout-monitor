#ifndef DATETIME_H
#define DATETIME_H

#include <Arduino.h>

#define SEC_PER_DAY 86400UL
#define BASE_YEAR 2000
#define MONTH_NAMES "JanFebMarAprMayJunJulAugSepOctNovDec"

struct DateTime {
    int16_t year;
    int8_t month; // 0-11
    int8_t day;
    int8_t hour;
    int8_t minute;
};

// seconds since BASE_YEAR
unsigned long bootSeconds = 0;

bool isLeapYear(int16_t year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int8_t daysInMonth(int16_t year, int8_t month) {
    if (month == 1) return isLeapYear(year) ? 29 : 28;
    return (month == 3 || month == 5 || month == 8 || month == 10) ? 30 : 31;
}

void setupClock() {
    const char *dateStr = __DATE__; // "Mmm dd yyyy"
    const char *timeStr = __TIME__; // "hh:mm:ss"
    int8_t month = String(MONTH_NAMES).indexOf(String(dateStr).substring(0, 3)) / 3;
    int16_t year = atoi(dateStr + 7);
    unsigned long days = atoi(dateStr + 4) - 1;
    for (int16_t y = BASE_YEAR; y < year; ++y) days += isLeapYear(y) ? 366 : 365;
    for (int8_t m = 0; m < month; ++m) days += daysInMonth(year, m);
    bootSeconds = days * SEC_PER_DAY + atoi(timeStr) * 3600UL + atoi(timeStr + 3) * 60UL + atoi(timeStr + 6);
}

void getDateTime(DateTime *dt) {
    unsigned long now = bootSeconds + millis() / 1000;
    unsigned long days = now / SEC_PER_DAY;
    unsigned long secs = now % SEC_PER_DAY;
    dt->hour = secs / 3600;
    dt->minute = secs % 3600 / 60;
    dt->year = BASE_YEAR;
    while (days >= (isLeapYear(dt->year) ? 366UL : 365UL)) {
        days -= isLeapYear(dt->year) ? 366 : 365;
        dt->year++;
    }
    dt->month = 0;
    while (days >= (unsigned long)daysInMonth(dt->year, dt->month)) {
        days -= daysInMonth(dt->year, dt->month);
        dt->month++;
    }
    dt->day = days + 1;
}

// "13:19"
String formatTime(DateTime *dt) {
    char buf[6];
    snprintf(buf, sizeof(buf), "%02d:%02d", dt->hour, dt->minute);
    return String(buf);
}

// "MM:SS"
String formatElapsed(unsigned long ms) {
    char buf[12];
    snprintf(buf, sizeof(buf), "%02lu:%02lu", ms / 60000, ms / 1000 % 60);
    return String(buf);
}

// "2026/12/15"
String formatDateNum(DateTime *dt) {
    char buf[11];
    snprintf(buf, sizeof(buf), "%04d/%02d/%02d", dt->year, dt->month + 1, dt->day);
    return String(buf);
}

// "Oct 20 2026"
String formatDate(DateTime *dt) {
    return String(MONTH_NAMES).substring(dt->month * 3, dt->month * 3 + 3) + " " + String(dt->day) + " " + String(dt->year);
}

#endif // DATETIME_H
