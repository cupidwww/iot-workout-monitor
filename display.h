#ifndef DISPLAY_H
#define DISPLAY_H

#include <U8g2lib.h>

#define W 128
#define H 64

#define S_CL 4
#define S_DA 5

#define FONT_NORMAL u8g2_font_bytesize_tf

U8G2_SSD1306_128X64_NONAME_F_HW_I2C dispA(U8G2_R0, U8X8_PIN_NONE);
U8G2_SSD1306_128X64_NONAME_F_SW_I2C dispB(U8G2_R0, S_CL, S_DA, U8X8_PIN_NONE);

int8_t fontMaxHeight = 18; // update in setup()

#define CTX_IDLE 0
#define CTX_STARTED 1
#define CTX_ENDED 2

static unsigned int ctx = CTX_IDLE;

// status transition in ctxList is one-way
void nextCtx() {
    ctx = (ctx + 1) % 3;
}

struct DispCtx {
    U8G2 *display;
    int8_t currentLine;
    int8_t fontMaxHeight;
    DispCtx(U8G2 *d) {
        this->display = d;
        this->currentLine = 0;
        this->fontMaxHeight = d->getAscent() - d->getDescent();
    }
};

DispCtx dispACtx(&dispA);
DispCtx dispBCtx(&dispB);

void setupDisp(DispCtx *dispCtx) {
    U8G2 *device = dispCtx->display;
    device->begin();
    device->setFontPosTop();
    device->clearBuffer();
    device->setFont(FONT_NORMAL);
    fontMaxHeight = device->getAscent() - device->getDescent();
    dispCtx->fontMaxHeight = fontMaxHeight;
}

void moveToLine(U8G2 *display, int8_t lineNum, int8_t x_offset = 0, int8_t y_offset = 0) {
    display->setCursor(0 + x_offset, lineNum * fontMaxHeight + y_offset + 2);
}

bool printLine(DispCtx *dispCtx, String str) {
    if ((dispCtx->currentLine + 1) * dispCtx->fontMaxHeight + 2 > H) return false;
    moveToLine(dispCtx->display, dispCtx->currentLine);
    dispCtx->display->print(str);
    (dispCtx->currentLine)++;
    return true;
}

void pixel(DispCtx *dispCtx, int8_t x, int8_t y) {
    dispCtx->display->drawPixel(x, y);
}

// bold: extra px drawn above and below
void hCurve(DispCtx *dispCtx, int8_t *yArray, int16_t len = W, int8_t bold = 0) {
    for (int8_t d = -bold; d <= bold; ++d) {
        if (len == 1) pixel(dispCtx, 0, yArray[0] + d);
        for (int16_t i = 1; i < len; ++i) {
            dispCtx->display->drawLine(i - 1, yArray[i - 1] + d, i, yArray[i] + d);
        }
    }
}

// history
struct CurveBuf {
    float values[W];
    int16_t len;
    float span;
    float low;
    float high;
};

void resetCurve(CurveBuf *curve, float span) {
    curve->len = 0;
    curve->span = span;
}

void pushCurve(CurveBuf *curve, float v) {
    if (curve->len == 0) {
        curve->low = v;
        curve->high = v + curve->span;
    }
    if (curve->len == W) {
        memmove(curve->values, curve->values + 1, (W - 1) * sizeof(float));
        curve->len--;
    }
    curve->values[curve->len++] = v;
    curve->low = min(curve->low, v);
    curve->high = max(curve->high, v);
}

void drawCurve(DispCtx *dispCtx, CurveBuf *curve, int8_t top, int8_t bottom, int8_t bold = 0) {
    int8_t yArray[W];
    for (int16_t i = 0; i < curve->len; ++i) {
        yArray[i] = bottom - (curve->values[i] - curve->low) / (curve->high - curve->low) * (bottom - top);
    }
    if (curve->len > 0) hCurve(dispCtx, yArray, curve->len, bold);
}

void printCenter(DispCtx *dispCtx, int8_t y, String str) {
    U8G2 *d = dispCtx->display;
    d->setCursor((W - d->getStrWidth(str.c_str())) / 2, y);
    d->print(str);
}

// y = top of the box
void printBoxed(DispCtx *dispCtx, int8_t y, String str, int8_t padding, int8_t radius) {
    int8_t w = dispCtx->display->getStrWidth(str.c_str()) + 2 * padding;
    dispCtx->display->drawRFrame((W - w) / 2, y, w, dispCtx->fontMaxHeight + 2 * padding, radius);
    printCenter(dispCtx, y + padding, str);
}

void roundFrame(DispCtx *dispCtx, int8_t margin, int8_t radius) {
    dispCtx->display->drawRFrame(margin, margin, W - 2 * margin, H - 2 * margin, radius);
}

void clear(DispCtx *dispCtx) {
    dispCtx->display->clearBuffer();
    dispCtx->currentLine = 0;
}

void send(DispCtx *dispCtx) {
    dispCtx->display->sendBuffer();
}

#endif // DISPLAY_H
