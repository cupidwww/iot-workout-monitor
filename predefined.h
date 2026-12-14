#ifndef PREDEFINED_H
#define PREDEFINED_H

#define BUS_CLOCK 400000
#define REFRESH_TIME 500
#define DHT_REFRESH_TIME 2100
#define CO2_REFRESH_TIME 2500
#define MIC_SAMPLE_WINDOW 25

#define IDLE_FRAME_MARGIN 2
#define IDLE_FRAME_RADIUS 4
#define IDLE_LINE_GAP 4

#define BUTTON_PIN 3
#define DHT_PIN 2
#define MIC_PIN A1

#define ANALOG_PIN_RESOLUTION 12 // 2 >> 12 - 1 = 4095

// Definition guard from Sensirion SCD30 driver's repo
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

#endif // PREDEFINED_H
