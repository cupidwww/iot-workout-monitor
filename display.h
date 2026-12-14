#ifndef DISPLAY_H
#define DISPLAY_H

#include <U8g2lib.h>

#define W 128
#define H 64

#define S_CL 4
#define S_DA 5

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
    device->setFont(u8g2_font_bytesize_tf);
    fontMaxHeight = device->getAscent() - device->getDescent();
    dispCtx->fontMaxHeight = fontMaxHeight;
}

void moveToLine(U8G2 *display, int8_t lineNum, int8_t x_offset = 0, int8_t y_offset = 0) {
    display->setCursor(0 + x_offset, lineNum * fontMaxHeight + y_offset + 2);
}

bool printLine(DispCtx *dispCtx, String str) {
    if (dispCtx->fontMaxHeight * dispCtx->currentLine > H) return false;
    moveToLine(dispCtx->display, dispCtx->currentLine);
    dispCtx->display->print(str);
    (dispCtx->currentLine)++;
    return true;
}

void pixel(DispCtx *dispCtx, int8_t x, int8_t y) {
    dispCtx->display->drawPixel(x, y);
}

void hCurve(DispCtx *dispCtx, int8_t *yArray) {
    for (int8_t i = 0; i < W; ++i) {
        pixel(dispCtx, i, yArray[i]);
    }
}

void printCenter(DispCtx *dispCtx, int8_t y, String str) {
    U8G2 *d = dispCtx->display;
    d->setCursor((W - d->getStrWidth(str.c_str())) / 2, y);
    d->print(str);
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
