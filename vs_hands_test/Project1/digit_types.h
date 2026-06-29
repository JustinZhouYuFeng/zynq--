#ifndef DIGIT_TYPES_H
#define DIGIT_TYPES_H

#include <cstddef>
#include <string>
#include <vector>

struct DigitSample {
    std::vector<float> pixels;
    int label;
};

struct GrayImage {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;

    unsigned char at(int x, int y) const {
        return pixels[static_cast<size_t>(y) * width + x];
    }
};

struct ImageComponent {
    int pixels = 0;
    int x1 = 0;
    int y1 = 0;
    int x2 = 0;
    int y2 = 0;
};

#endif
