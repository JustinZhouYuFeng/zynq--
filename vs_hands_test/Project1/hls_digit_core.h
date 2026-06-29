#ifndef HLS_DIGIT_CORE_H
#define HLS_DIGIT_CORE_H

#define HLS_MAX_W 1800
#define HLS_MAX_H 1300
#define HLS_MAX_PIXELS (HLS_MAX_W * HLS_MAX_H)
#define HLS_MAX_DIGITS 32
#define HLS_GRID 28

struct DigitBox {
    int x1;
    int y1;
    int x2;
    int y2;
    int pixels;
};

int recognize_digits(
    const unsigned char gray[HLS_MAX_PIXELS],
    int width,
    int height,
    int threshold,
    int min_pixels,
    int digit_template_mode,
    int labels[HLS_MAX_DIGITS],
    DigitBox boxes[HLS_MAX_DIGITS]);

#endif
