#include <U8g2lib.h>
#include <DHT.h>

#define W 128
#define H 64

#define BUS_CLOCK 400000
#define REFRESH_TIME 500
#define DHT_REFRESH_TIME 2100

#define S_CL 4
#define S_DA 5

#define BUTTON_PIN 3
#define DHT_PIN 2

U8G2_SSD1306_128X64_NONAME_F_HW_I2C dispA(U8G2_R0, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_NONAME_F_SW_I2C dispB(U8G2_R0, S_CL, S_DA, U8X8_PIN_NONE);

DHT dht(DHT_PIN, DHT22);

unsigned long last = 0;
unsigned long lastDht = 0;

void setupDisp(U8G2 *device) {
    device->begin();
    device->setFontPosTop();
    device->clearBuffer();
    device->setFont(u8g2_font_bytesize_te);
}

void setup() {
    Serial.begin(115200);

    // Display
    dispA.setBusClock(BUS_CLOCK);
    setupDisp(&dispA);
    setupDisp(&dispB);
    
    // Button
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    // DHT
    dht.begin();

    // Analog Read (battery voltage)
    analogReadResolution(12);
}

short number = 0;
float temp = 0.0f;
float humid = 0.0f;
float bat_v = 0.0f;

void loop() {
    if (millis() - last < REFRESH_TIME) return;
    last = millis();

    if (millis() - lastDht >= DHT_REFRESH_TIME) {
        temp = dht.readTemperature();
        humid = dht.readHumidity();
        lastDht = millis();
        bat_v = analogRead(ADC_BATTERY) * 4.3f / 4095.0f;
    }

    dispA.clearBuffer();
    dispA.setCursor(0, 0);
    dispA.print("Humidity");
    dispA.setCursor(0, 25);
    dispA.print(String() + humid);
    dispA.setCursor(0, 50);
    dispA.print("B: " + String(bat_v, 2) + " V");
    dispA.sendBuffer();

    dispB.clearBuffer();
    dispB.setCursor(0, 0);
    dispB.print("Temperature");
    dispB.setCursor(0, 25);
    dispB.print(String() + temp);
    dispB.sendBuffer();

    if (digitalRead(BUTTON_PIN) == LOW) {
        number += 1;
    }
}
