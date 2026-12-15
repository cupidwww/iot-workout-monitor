#ifndef PREDEFINED_H
#define PREDEFINED_H

#define BUS_CLOCK 400000
#define REFRESH_TIME_A 100
#define REFRESH_TIME_B 500
#define DHT_REFRESH_TIME 2100
#define CO2_REFRESH_TIME 2500
#define MIC_SAMPLE_WINDOW 25

#define IDLE_FRAME_MARGIN 2
#define FRAME_RADIUS 4
#define BOX_PADDING 4
#define LINE_GAP 4
#define CURVE_GAP 2
#define CURVE_BOLD 1

// effort estimation
#define ROOM_VOLUME 30.0f // m3
#define CO2_OUTDOOR 420.0f // ppm
#define AIR_CHANGE_RATE (0.5f / 3600.0f) // 1/s, decay test
#define G_REST 0.27f // L/min, typical adult at rest
#define RER 0.85f
#define KCAL_PER_L_O2 4.9f
#define CO2_WINDOW 60000UL // ms
#define CO2_MIN_SAMPLES 5
#define CO2_BUF_SIZE 32
#define CO2_CURVE_SPAN 1000.0f // ppm

// beat detection
#define BEAT_RATIO 1.5f // if p2p > average * ratio
#define BEAT_MIN_P2P 50
#define BEAT_MIN_INTERVAL 150 // ms
#define BEAT_AVG_ALPHA 0.02f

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
