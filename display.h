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

void setupDisp(U8G2 *device) {
    device->begin();
    device->setFontPosTop();
    device->clearBuffer();
    device->setFont(u8g2_font_bytesize_tf);
    fontMaxHeight = device->getAscent() - device->getDescent();
}

void moveToLine(U8G2 *display, int8_t lineNum, int8_t x_offset = 0, int8_t y_offset = 0) {
    display->setCursor(0 + x_offset, lineNum * fontMaxHeight + y_offset + 2);
}



#endif // DISPLAY_H
