#include "handwriting.h"
#include "text.h"
#include <stdio.h>

struct DigitBox {
    int x1;
    int y1;
    int x2;
    int y2;
    int pixels;
};

static int frame_index(int x, int y)
{
    return y * MAX_WIDTH + x;
}

static unsigned char get_b(DDR_PIXEL p) { return (unsigned char)(p & 0xff); }
static unsigned char get_g(DDR_PIXEL p) { return (unsigned char)((p >> 8) & 0xff); }
static unsigned char get_r(DDR_PIXEL p) { return (unsigned char)((p >> 16) & 0xff); }

static DDR_PIXEL make_pixel(unsigned char b, unsigned char g, unsigned char r)
{
    return ((DDR_PIXEL)r << 16) | ((DDR_PIXEL)g << 8) | (DDR_PIXEL)b;
}

static float sigmoid_limited(float x)
{
    if (x >= 4.0f) {
        return 1.0f;
    }
    if (x <= -4.0f) {
        return 0.0f;
    }
    return 0.5f + x * 0.125f;
}

static int choose_threshold(int min_value, int max_value)
{
    if (max_value > 245) {
        return 200;
    }
    if (min_value < 20 && max_value < 230) {
        return 60;
    }
    return (min_value + max_value) / 2;
}

static void sort_boxes(DigitBox boxes[MAX_DIGITS], int count)
{
    for (int i = 1; i < count; ++i) {
        DigitBox key = boxes[i];
        int j = i - 1;
        while (j >= 0 && (boxes[j].y1 > key.y1 ||
               (boxes[j].y1 == key.y1 && boxes[j].x1 > key.x1))) {
            boxes[j + 1] = boxes[j];
            --j;
        }
        boxes[j + 1] = key;
    }
}

static void prepare_gray_and_seen(volatile DDR_PIXEL *in_frame,
                                  volatile unsigned char *gray_buf,
                                  volatile unsigned char *seen_buf,
                                  int width,
                                  int height,
                                  int& min_value,
                                  int& max_value)
{
    min_value = 255;
    max_value = 0;

    for (int y = 0; y < MAX_HEIGHT; ++y) {
        for (int x = 0; x < MAX_WIDTH; ++x) {
            const int idx = frame_index(x, y);
            unsigned char gray = 255;
            if (x < width && y < height) {
                const DDR_PIXEL p = in_frame[idx];
                const unsigned char b = get_b(p);
                const unsigned char g = get_g(p);
                const unsigned char r = get_r(p);
                gray = (unsigned char)((38 * r + 75 * g + 15 * b) >> 7);
                if (gray < min_value) min_value = gray;
                if (gray > max_value) max_value = gray;
            }
            gray_buf[idx] = gray;
            seen_buf[idx] = 0;
        }
    }
}

static int find_digit_components(volatile unsigned char *gray_buf,
                                 volatile unsigned char *seen_buf,
                                 volatile unsigned int *queue_buf,
                                 int width,
                                 int height,
                                 int threshold,
                                 int min_pixels,
                                 DigitBox boxes[MAX_DIGITS])
{
    int count = 0;

    for (int y = 0; y < MAX_HEIGHT; ++y) {
        for (int x = 0; x < MAX_WIDTH; ++x) {
            if (x >= width || y >= height) {
                continue;
            }

            const int start = frame_index(x, y);
            if (seen_buf[start] || gray_buf[start] >= threshold) {
                continue;
            }

            DigitBox box;
            box.x1 = x;
            box.y1 = y;
            box.x2 = x;
            box.y2 = y;
            box.pixels = 0;

            int head = 0;
            int tail = 0;
            queue_buf[tail++] = ((unsigned int)y << 16) | (unsigned int)x;
            seen_buf[start] = 1;

            while (head < tail && head < MAX_PIXELS) {
                const unsigned int packed = queue_buf[head++];
                const int cx = (int)(packed & 0xffff);
                const int cy = (int)((packed >> 16) & 0xffff);

                ++box.pixels;
                if (cx < box.x1) box.x1 = cx;
                if (cy < box.y1) box.y1 = cy;
                if (cx > box.x2) box.x2 = cx;
                if (cy > box.y2) box.y2 = cy;

                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int nx = cx + dx;
                        const int ny = cy + dy;
                        if (nx < 0 || ny < 0 || nx >= width || ny >= height) {
                            continue;
                        }
                        const int ni = frame_index(nx, ny);
                        if (!seen_buf[ni] && gray_buf[ni] < threshold) {
                            seen_buf[ni] = 1;
                            if (tail < MAX_PIXELS) {
                                queue_buf[tail++] = ((unsigned int)ny << 16) | (unsigned int)nx;
                            }
                        }
                    }
                }
            }

            ++box.x2;
            ++box.y2;
            if (box.pixels >= min_pixels && count < MAX_DIGITS) {
                boxes[count++] = box;
            }
        }
    }

    sort_boxes(boxes, count);
    return count;
}

static void component_to_28x28(volatile unsigned char *gray_buf,
                               const DigitBox& comp,
                               int threshold,
                               float out_pix[784])
{
    int x1 = comp.x1;
    int y1 = comp.y1;
    int x2 = comp.x2;
    int y2 = comp.y2;

    bool found = false;
    for (int y = comp.y1; y < comp.y2; ++y) {
        for (int x = comp.x1; x < comp.x2; ++x) {
            if (gray_buf[frame_index(x, y)] < threshold) {
                if (!found) {
                    x1 = x;
                    y1 = y;
                    x2 = x;
                    y2 = y;
                    found = true;
                } else {
                    if (x < x1) x1 = x;
                    if (y < y1) y1 = y;
                    if (x > x2) x2 = x;
                    if (y > y2) y2 = y;
                }
            }
        }
    }
    ++x2;
    ++y2;

    const int bw = (x2 - x1) > 1 ? (x2 - x1) : 1;
    const int bh = (y2 - y1) > 1 ? (y2 - y1) : 1;
    const int max_side = bw > bh ? bw : bh;
    const float scale = 20.0f / (float)max_side;
    int out_w = (int)floorf((float)bw * scale + 0.5f);
    int out_h = (int)floorf((float)bh * scale + 0.5f);
    if (out_w < 1) out_w = 1;
    if (out_h < 1) out_h = 1;
    const int off_x = (DIGIT_GRID - out_w) / 2;
    const int off_y = (DIGIT_GRID - out_h) / 2;

    for (int i = 0; i < 784; ++i) {
        out_pix[i] = 0.0f;
    }

    for (int oy = 0; oy < out_h; ++oy) {
        for (int ox = 0; ox < out_w; ++ox) {
            int sx = x1 + (int)(((float)ox + 0.5f) * (float)bw / (float)out_w);
            int sy = y1 + (int)(((float)oy + 0.5f) * (float)bh / (float)out_h);
            if (sx >= x2) sx = x2 - 1;
            if (sy >= y2) sy = y2 - 1;
            out_pix[(off_y + oy) * DIGIT_GRID + off_x + ox] =
                gray_buf[frame_index(sx, sy)] < threshold ? 1.0f : 0.0f;
        }
    }
}

static int predict_digit(const float input_pix[784], float scores[10])
{
    static const float weight1[784][32] = {
#include "weight1.dat"
    };
    static const float weight2[32][16] = {
#include "weight2.dat"
    };
    static const float bias1[32] = {
#include "bias1.dat"
    };
    static const float bias2[16] = {
#include "bias2.dat"
    };

#if HLS_HIDDEN_LAYER_COUNT == 2
    static const float weight3[16][10] = {
#include "weight3.dat"
    };
    static const float bias3[10] = {
#include "bias3.dat"
    };
#elif HLS_HIDDEN_LAYER_COUNT == 3
    static const float weight3[16][16] = {
#include "weight3.dat"
    };
    static const float weight4[16][10] = {
#include "weight4.dat"
    };
    static const float bias3[16] = {
#include "bias3.dat"
    };
    static const float bias4[10] = {
#include "bias4.dat"
    };
#elif HLS_HIDDEN_LAYER_COUNT == 4
    static const float weight3[16][16] = {
#include "weight3.dat"
    };
    static const float weight4[16][16] = {
#include "weight4.dat"
    };
    static const float weight5[16][10] = {
#include "weight5.dat"
    };
    static const float bias3[16] = {
#include "bias3.dat"
    };
    static const float bias4[16] = {
#include "bias4.dat"
    };
    static const float bias5[10] = {
#include "bias5.dat"
    };
#elif HLS_HIDDEN_LAYER_COUNT == 5
    static const float weight3[16][16] = {
#include "weight3.dat"
    };
    static const float weight4[16][16] = {
#include "weight4.dat"
    };
    static const float weight5[16][16] = {
#include "weight5.dat"
    };
    static const float weight6[16][10] = {
#include "weight6.dat"
    };
    static const float bias3[16] = {
#include "bias3.dat"
    };
    static const float bias4[16] = {
#include "bias4.dat"
    };
    static const float bias5[16] = {
#include "bias5.dat"
    };
    static const float bias6[10] = {
#include "bias6.dat"
    };
#endif

    float a1[32];
    float a2[16];
    float a3[16];
    float a4[16];
    float a5[16];
    float logits[10];

    for (int j = 0; j < 32; ++j) {
        float sum = bias1[j];
        for (int i = 0; i < 784; ++i) {
            sum += input_pix[i] * weight1[i][j];
        }
        a1[j] = sigmoid_limited(sum);
    }

    for (int j = 0; j < 16; ++j) {
        float sum = bias2[j];
        for (int i = 0; i < 32; ++i) {
            sum += a1[i] * weight2[i][j];
        }
        a2[j] = sigmoid_limited(sum);
    }

#if HLS_HIDDEN_LAYER_COUNT == 2
    float max_logit = -3.4e38f;
    for (int j = 0; j < 10; ++j) {
        float sum = bias3[j];
        for (int i = 0; i < 16; ++i) {
            sum += a2[i] * weight3[i][j];
        }
        logits[j] = sum;
        if (sum > max_logit) {
            max_logit = sum;
        }
    }
#elif HLS_HIDDEN_LAYER_COUNT == 3
    for (int j = 0; j < 16; ++j) {
        float sum = bias3[j];
        for (int i = 0; i < 16; ++i) {
            sum += a2[i] * weight3[i][j];
        }
        a3[j] = sigmoid_limited(sum);
    }

    float max_logit = -3.4e38f;
    for (int j = 0; j < 10; ++j) {
        float sum = bias4[j];
        for (int i = 0; i < 16; ++i) {
            sum += a3[i] * weight4[i][j];
        }
        logits[j] = sum;
        if (sum > max_logit) {
            max_logit = sum;
        }
    }
#elif HLS_HIDDEN_LAYER_COUNT == 4
    for (int j = 0; j < 16; ++j) {
        float sum = bias3[j];
        for (int i = 0; i < 16; ++i) {
            sum += a2[i] * weight3[i][j];
        }
        a3[j] = sigmoid_limited(sum);
    }

    for (int j = 0; j < 16; ++j) {
        float sum = bias4[j];
        for (int i = 0; i < 16; ++i) {
            sum += a3[i] * weight4[i][j];
        }
        a4[j] = sigmoid_limited(sum);
    }

    float max_logit = -3.4e38f;
    for (int j = 0; j < 10; ++j) {
        float sum = bias5[j];
        for (int i = 0; i < 16; ++i) {
            sum += a4[i] * weight5[i][j];
        }
        logits[j] = sum;
        if (sum > max_logit) {
            max_logit = sum;
        }
    }
#elif HLS_HIDDEN_LAYER_COUNT == 5
    for (int j = 0; j < 16; ++j) {
        float sum = bias3[j];
        for (int i = 0; i < 16; ++i) {
            sum += a2[i] * weight3[i][j];
        }
        a3[j] = sigmoid_limited(sum);
    }

    for (int j = 0; j < 16; ++j) {
        float sum = bias4[j];
        for (int i = 0; i < 16; ++i) {
            sum += a3[i] * weight4[i][j];
        }
        a4[j] = sigmoid_limited(sum);
    }

    for (int j = 0; j < 16; ++j) {
        float sum = bias5[j];
        for (int i = 0; i < 16; ++i) {
            sum += a4[i] * weight5[i][j];
        }
        a5[j] = sigmoid_limited(sum);
    }

    float max_logit = -3.4e38f;
    for (int j = 0; j < 10; ++j) {
        float sum = bias6[j];
        for (int i = 0; i < 16; ++i) {
            sum += a5[i] * weight6[i][j];
        }
        logits[j] = sum;
        if (sum > max_logit) {
            max_logit = sum;
        }
    }
#endif

    int best = 0;
    for (int j = 0; j < 10; ++j) {
        scores[j] = logits[j];
        if (logits[j] > logits[best]) {
            best = j;
        }
    }
    return best;
}

static void video_box_color(unsigned char& b, unsigned char& g, unsigned char& r)
{
#if BOX_COLOR == BOX_COLOR_RED
    b = 0x00; g = 0x00; r = 0xff;
#elif BOX_COLOR == BOX_COLOR_BLUE
    b = 0xff; g = 0x00; r = 0x00;
#elif BOX_COLOR == BOX_COLOR_GREEN
    b = 0x00; g = 0xff; r = 0x00;
#else
#error "BOX_COLOR must be BOX_COLOR_RED, BOX_COLOR_BLUE, or BOX_COLOR_GREEN"
#endif
}

static void roi_to_28x28(unsigned char roi[CAPTURE_REGION_SIZE][CAPTURE_REGION_SIZE],
                         int threshold,
                         float out_pix[784])
{
    int x1 = CAPTURE_REGION_SIZE;
    int y1 = CAPTURE_REGION_SIZE;
    int x2 = -1;
    int y2 = -1;

    for (int y = 0; y < CAPTURE_REGION_SIZE; ++y) {
        for (int x = 0; x < CAPTURE_REGION_SIZE; ++x) {
            if (roi[y][x] < threshold) {
                if (x < x1) x1 = x;
                if (y < y1) y1 = y;
                if (x > x2) x2 = x;
                if (y > y2) y2 = y;
            }
        }
    }

    for (int i = 0; i < 784; ++i) {
        out_pix[i] = 0.0f;
    }

    if (x2 < x1 || y2 < y1) {
        return;
    }

    ++x2;
    ++y2;
    const int bw = (x2 - x1) > 1 ? (x2 - x1) : 1;
    const int bh = (y2 - y1) > 1 ? (y2 - y1) : 1;
    const int max_side = bw > bh ? bw : bh;
    const int out_w = (bw * 20 + max_side / 2) / max_side;
    const int out_h = (bh * 20 + max_side / 2) / max_side;
    const int safe_w = out_w < 1 ? 1 : out_w;
    const int safe_h = out_h < 1 ? 1 : out_h;
    const int off_x = (DIGIT_GRID - safe_w) / 2;
    const int off_y = (DIGIT_GRID - safe_h) / 2;

    for (int oy = 0; oy < safe_h; ++oy) {
        for (int ox = 0; ox < safe_w; ++ox) {
            int sx = x1 + ((ox * bw) + safe_w / 2) / safe_w;
            int sy = y1 + ((oy * bh) + safe_h / 2) / safe_h;
            if (sx >= x2) sx = x2 - 1;
            if (sy >= y2) sy = y2 - 1;
            out_pix[(off_y + oy) * DIGIT_GRID + off_x + ox] =
                roi[sy][sx] < threshold ? 1.0f : 0.0f;
        }
    }
}

static int digit_glyph_bit(int digit, int y, int x);

enum VideoRecState {
    REC_IDLE = 0,
    REC_MINMAX,
    REC_CLEAR_INPUT,
    REC_BBOX,
    REC_SCALE,
    REC_L1,
    REC_L2,
    REC_H3,
    REC_H4,
    REC_H5,
    REC_LOGITS,
    REC_COPY_PIX,
    REC_COPY_SCORE
};

static int video_recognition_step(
    unsigned char roi[VIDEO_TOP_ROI_BANKS][CAPTURE_REGION_SIZE][CAPTURE_REGION_SIZE],
    int start_bank,
    float pix_dealed[784],
    float mnist_pix[10],
    int& digit_count,
    int& digit_out,
    int& display_digit)
{
    static const float weight1[784][32] = {
#include "weight1.dat"
    };
    static const float weight2[32][16] = {
#include "weight2.dat"
    };
    static const float bias1[32] = {
#include "bias1.dat"
    };
    static const float bias2[16] = {
#include "bias2.dat"
    };

#if HLS_HIDDEN_LAYER_COUNT == 2
    static const float weight3[16][10] = {
#include "weight3.dat"
    };
    static const float bias3[10] = {
#include "bias3.dat"
    };
#elif HLS_HIDDEN_LAYER_COUNT == 3
    static const float weight3[16][16] = {
#include "weight3.dat"
    };
    static const float weight4[16][10] = {
#include "weight4.dat"
    };
    static const float bias3[16] = {
#include "bias3.dat"
    };
    static const float bias4[10] = {
#include "bias4.dat"
    };
#elif HLS_HIDDEN_LAYER_COUNT == 4
    static const float weight3[16][16] = {
#include "weight3.dat"
    };
    static const float weight4[16][16] = {
#include "weight4.dat"
    };
    static const float weight5[16][10] = {
#include "weight5.dat"
    };
    static const float bias3[16] = {
#include "bias3.dat"
    };
    static const float bias4[16] = {
#include "bias4.dat"
    };
    static const float bias5[10] = {
#include "bias5.dat"
    };
#elif HLS_HIDDEN_LAYER_COUNT == 5
    static const float weight3[16][16] = {
#include "weight3.dat"
    };
    static const float weight4[16][16] = {
#include "weight4.dat"
    };
    static const float weight5[16][16] = {
#include "weight5.dat"
    };
    static const float weight6[16][10] = {
#include "weight6.dat"
    };
    static const float bias3[16] = {
#include "bias3.dat"
    };
    static const float bias4[16] = {
#include "bias4.dat"
    };
    static const float bias5[16] = {
#include "bias5.dat"
    };
    static const float bias6[10] = {
#include "bias6.dat"
    };
#endif

    static int state = REC_IDLE;
    static int bank = 0;
    static int idx = 0;
    static int min_value = 255;
    static int max_value = 0;
    static int threshold = 200;
    static int x1 = 0;
    static int y1 = 0;
    static int x2 = -1;
    static int y2 = -1;
    static int bw = 1;
    static int bh = 1;
    static int safe_w = 1;
    static int safe_h = 1;
    static int off_x = 0;
    static int off_y = 0;
    static int mac_i = 0;
    static int mac_j = 0;
    static float sum = 0.0f;
    static float max_logit = -3.4e38f;
    static int best = 0;
    static float input_pix[784];
    static float scores[10];
    static float a1[32];
    static float a2[16];
    static float a3[16];
    static float a4[16];
    static float a5[16];
    static float logits[10];

    if (state == REC_IDLE) {
        if (start_bank < 0) {
            return 0;
        }
        bank = start_bank;
        idx = 0;
        min_value = 255;
        max_value = 0;
        state = REC_MINMAX;
    }

    switch (state) {
    case REC_MINMAX: {
        const int y = idx / CAPTURE_REGION_SIZE;
        const int x = idx - y * CAPTURE_REGION_SIZE;
        const unsigned char gray = roi[bank][y][x];
        if (gray < min_value) min_value = gray;
        if (gray > max_value) max_value = gray;
        ++idx;
        if (idx >= CAPTURE_REGION_SIZE * CAPTURE_REGION_SIZE) {
            threshold = choose_threshold(min_value, max_value);
            idx = 0;
            state = REC_CLEAR_INPUT;
        }
        break;
    }
    case REC_CLEAR_INPUT:
        input_pix[idx] = 0.0f;
        ++idx;
        if (idx >= 784) {
            idx = 0;
            x1 = CAPTURE_REGION_SIZE;
            y1 = CAPTURE_REGION_SIZE;
            x2 = -1;
            y2 = -1;
            state = REC_BBOX;
        }
        break;
    case REC_BBOX: {
        const int y = idx / CAPTURE_REGION_SIZE;
        const int x = idx - y * CAPTURE_REGION_SIZE;
        if (roi[bank][y][x] < threshold) {
            if (x < x1) x1 = x;
            if (y < y1) y1 = y;
            if (x > x2) x2 = x;
            if (y > y2) y2 = y;
        }
        ++idx;
        if (idx >= CAPTURE_REGION_SIZE * CAPTURE_REGION_SIZE) {
            if (x2 < x1 || y2 < y1) {
                digit_count = 0;
                digit_out = -1;
                display_digit = -1;
                state = REC_IDLE;
                break;
            }
            ++x2;
            ++y2;
            bw = (x2 - x1) > 1 ? (x2 - x1) : 1;
            bh = (y2 - y1) > 1 ? (y2 - y1) : 1;
            {
                const int max_side = bw > bh ? bw : bh;
                const int out_w = (bw * 20 + max_side / 2) / max_side;
                const int out_h = (bh * 20 + max_side / 2) / max_side;
                safe_w = out_w < 1 ? 1 : out_w;
                safe_h = out_h < 1 ? 1 : out_h;
                off_x = (DIGIT_GRID - safe_w) / 2;
                off_y = (DIGIT_GRID - safe_h) / 2;
            }
            idx = 0;
            state = REC_SCALE;
        }
        break;
    }
    case REC_SCALE: {
        const int oy = idx / safe_w;
        const int ox = idx - oy * safe_w;
        int sx = x1 + ((ox * bw) + safe_w / 2) / safe_w;
        int sy = y1 + ((oy * bh) + safe_h / 2) / safe_h;
        if (sx >= x2) sx = x2 - 1;
        if (sy >= y2) sy = y2 - 1;
        input_pix[(off_y + oy) * DIGIT_GRID + off_x + ox] =
            roi[bank][sy][sx] < threshold ? 1.0f : 0.0f;
        ++idx;
        if (idx >= safe_w * safe_h) {
            mac_i = 0;
            mac_j = 0;
            sum = 0.0f;
            state = REC_L1;
        }
        break;
    }
    case REC_L1:
        if (mac_i == 0) sum = bias1[mac_j];
        sum += input_pix[mac_i] * weight1[mac_i][mac_j];
        ++mac_i;
        if (mac_i >= 784) {
            a1[mac_j] = sigmoid_limited(sum);
            mac_i = 0;
            ++mac_j;
            if (mac_j >= 32) {
                mac_j = 0;
                state = REC_L2;
            }
        }
        break;
    case REC_L2:
        if (mac_i == 0) sum = bias2[mac_j];
        sum += a1[mac_i] * weight2[mac_i][mac_j];
        ++mac_i;
        if (mac_i >= 32) {
            a2[mac_j] = sigmoid_limited(sum);
            mac_i = 0;
            ++mac_j;
            if (mac_j >= 16) {
                mac_j = 0;
#if HLS_HIDDEN_LAYER_COUNT == 2
                max_logit = -3.4e38f;
                best = 0;
                state = REC_LOGITS;
#else
                state = REC_H3;
#endif
            }
        }
        break;
#if HLS_HIDDEN_LAYER_COUNT >= 3
    case REC_H3:
        if (mac_i == 0) sum = bias3[mac_j];
        sum += a2[mac_i] * weight3[mac_i][mac_j];
        ++mac_i;
        if (mac_i >= 16) {
            a3[mac_j] = sigmoid_limited(sum);
            mac_i = 0;
            ++mac_j;
            if (mac_j >= 16) {
                mac_j = 0;
#if HLS_HIDDEN_LAYER_COUNT == 3
                max_logit = -3.4e38f;
                best = 0;
                state = REC_LOGITS;
#else
                state = REC_H4;
#endif
            }
        }
        break;
#endif
#if HLS_HIDDEN_LAYER_COUNT >= 4
    case REC_H4:
        if (mac_i == 0) sum = bias4[mac_j];
        sum += a3[mac_i] * weight4[mac_i][mac_j];
        ++mac_i;
        if (mac_i >= 16) {
            a4[mac_j] = sigmoid_limited(sum);
            mac_i = 0;
            ++mac_j;
            if (mac_j >= 16) {
                mac_j = 0;
#if HLS_HIDDEN_LAYER_COUNT == 4
                max_logit = -3.4e38f;
                best = 0;
                state = REC_LOGITS;
#else
                state = REC_H5;
#endif
            }
        }
        break;
#endif
#if HLS_HIDDEN_LAYER_COUNT >= 5
    case REC_H5:
        if (mac_i == 0) sum = bias5[mac_j];
        sum += a4[mac_i] * weight5[mac_i][mac_j];
        ++mac_i;
        if (mac_i >= 16) {
            a5[mac_j] = sigmoid_limited(sum);
            mac_i = 0;
            ++mac_j;
            if (mac_j >= 16) {
                mac_j = 0;
                max_logit = -3.4e38f;
                best = 0;
                state = REC_LOGITS;
            }
        }
        break;
#endif
    case REC_LOGITS:
        if (mac_i == 0) {
#if HLS_HIDDEN_LAYER_COUNT == 2
            sum = bias3[mac_j];
#elif HLS_HIDDEN_LAYER_COUNT == 3
            sum = bias4[mac_j];
#elif HLS_HIDDEN_LAYER_COUNT == 4
            sum = bias5[mac_j];
#else
            sum = bias6[mac_j];
#endif
        }
#if HLS_HIDDEN_LAYER_COUNT == 2
        sum += a2[mac_i] * weight3[mac_i][mac_j];
#elif HLS_HIDDEN_LAYER_COUNT == 3
        sum += a3[mac_i] * weight4[mac_i][mac_j];
#elif HLS_HIDDEN_LAYER_COUNT == 4
        sum += a4[mac_i] * weight5[mac_i][mac_j];
#else
        sum += a5[mac_i] * weight6[mac_i][mac_j];
#endif
        ++mac_i;
        if (mac_i >= 16) {
            logits[mac_j] = sum;
            scores[mac_j] = sum;
            if (sum > max_logit) {
                max_logit = sum;
                best = mac_j;
            }
            mac_i = 0;
            ++mac_j;
            if (mac_j >= 10) {
                digit_count = 1;
                digit_out = best;
                display_digit = best;
                idx = 0;
                state = REC_COPY_PIX;
            }
        }
        break;
    case REC_COPY_PIX:
        pix_dealed[idx] = input_pix[idx];
        ++idx;
        if (idx >= 784) {
            idx = 0;
            state = REC_COPY_SCORE;
        }
        break;
    case REC_COPY_SCORE:
        mnist_pix[idx] = scores[idx];
        ++idx;
        if (idx >= 10) {
            state = REC_IDLE;
        }
        break;
    default:
        state = REC_IDLE;
        break;
    }

    return state != REC_IDLE;
}

void video_top(AXI_STREAM& input_axi,
               AXI_STREAM& output_axi,
               float pix_dealed[784],
               float mnist_pix[10],
               int& digit_count,
               int& digit_out)
{
#pragma HLS INTERFACE s_axilite port=return bundle=CRTL_BUS
#pragma HLS INTERFACE s_axilite port=digit_count bundle=CRTL_BUS
#pragma HLS INTERFACE s_axilite port=digit_out bundle=CRTL_BUS
#pragma HLS INTERFACE axis register both port=output_axi
#pragma HLS INTERFACE axis register both port=input_axi
#pragma HLS INTERFACE bram port=mnist_pix
#pragma HLS INTERFACE bram port=pix_dealed

    static unsigned char roi_gray[VIDEO_TOP_ROI_BANKS][CAPTURE_REGION_SIZE][CAPTURE_REGION_SIZE];
#pragma HLS RESOURCE variable=roi_gray core=RAM_2P_BRAM
    static int display_digit = -1;
    static int write_bank = 0;
    static int pending_bank = -1;

    const int roi_x0 = (VIDEO_WIDTH - CAPTURE_REGION_SIZE) / 2;
    const int roi_y0 = (VIDEO_HEIGHT - CAPTURE_REGION_SIZE) / 2;
    const int roi_x1 = roi_x0 + CAPTURE_REGION_SIZE;
    const int roi_y1 = roi_y0 + CAPTURE_REGION_SIZE;
    const int border = 4;
    const int digit_x0 = roi_x0;
    const int digit_y0 = (roi_y0 >= 40) ? (roi_y0 - 40) : (roi_y1 + 8);

    for (int y = 0; y < VIDEO_HEIGHT; ++y) {
        for (int x = 0; x < VIDEO_WIDTH; ++x) {
#pragma HLS PIPELINE II=1
            AXI_PIXEL pix = input_axi.read();

            unsigned char b = (unsigned char)(pix.data & 0xff);
            unsigned char g = (unsigned char)((pix.data >> 8) & 0xff);
            unsigned char r = (unsigned char)((pix.data >> 16) & 0xff);

            if (x >= roi_x0 && x < roi_x1 && y >= roi_y0 && y < roi_y1) {
                const unsigned char gray = (unsigned char)((38 * r + 75 * g + 15 * b) >> 7);
                roi_gray[write_bank][y - roi_y0][x - roi_x0] = gray;
            }

            const bool in_box_x = (x >= roi_x0 && x < roi_x1);
            const bool in_box_y = (y >= roi_y0 && y < roi_y1);
            const bool on_box_h = in_box_x && ((y >= roi_y0 && y < roi_y0 + border) ||
                                               (y >= roi_y1 - border && y < roi_y1));
            const bool on_box_v = in_box_y && ((x >= roi_x0 && x < roi_x0 + border) ||
                                               (x >= roi_x1 - border && x < roi_x1));
            if (on_box_h || on_box_v) {
                video_box_color(b, g, r);
                pix.data = ((ap_uint<24>)r << 16) | ((ap_uint<24>)g << 8) | (ap_uint<24>)b;
            }

            if (display_digit >= 0 &&
                x >= digit_x0 && x < digit_x0 + 16 &&
                y >= digit_y0 && y < digit_y0 + 32) {
                if (digit_glyph_bit(display_digit, y - digit_y0, x - digit_x0)) {
                    b = 0x00;
                    g = 0x00;
                    r = 0xff;
                    pix.data = ((ap_uint<24>)r << 16) | ((ap_uint<24>)g << 8) | (ap_uint<24>)b;
                }
            }

            output_axi.write(pix);
        }

        for (int step = 0; step < VIDEO_TOP_RECOG_CHUNK_STEPS; ++step) {
            const int start_bank = pending_bank;
            const int busy = video_recognition_step(roi_gray, start_bank,
                                                    pix_dealed, mnist_pix,
                                                    digit_count, digit_out,
                                                    display_digit);
            if (start_bank >= 0) {
                pending_bank = -1;
            }
            if (!busy) {
                break;
            }
        }
    }

    pending_bank = write_bank;
    write_bank = (write_bank + 1) % VIDEO_TOP_ROI_BANKS;
}

static int digit_glyph_bit(int digit, int y, int x)
{
    switch (digit) {
    case 0: return (num_0[y][x / 8] >> (x % 8)) & 1;
    case 1: return (num_1[y][x / 8] >> (x % 8)) & 1;
    case 2: return (num_2[y][x / 8] >> (x % 8)) & 1;
    case 3: return (num_3[y][x / 8] >> (x % 8)) & 1;
    case 4: return (num_4[y][x / 8] >> (x % 8)) & 1;
    case 5: return (num_5[y][x / 8] >> (x % 8)) & 1;
    case 6: return (num_6[y][x / 8] >> (x % 8)) & 1;
    case 7: return (num_7[y][x / 8] >> (x % 8)) & 1;
    case 8: return (num_8[y][x / 8] >> (x % 8)) & 1;
    case 9: return (num_9[y][x / 8] >> (x % 8)) & 1;
    default: return 0;
    }
}

static void draw_frame(volatile DDR_PIXEL *in_frame,
                       volatile DDR_PIXEL *out_frame,
                       const int labels[MAX_DIGITS],
                       const DigitBox boxes[MAX_DIGITS],
                       int count,
                       int width,
                       int height)
{
    for (int y = 0; y < MAX_HEIGHT; ++y) {
        for (int x = 0; x < MAX_WIDTH; ++x) {
            const int idx = frame_index(x, y);
            DDR_PIXEL p = 0;
            if (x < width && y < height) {
                p = in_frame[idx];
                unsigned char b = get_b(p);
                unsigned char g = get_g(p);
                unsigned char r = get_r(p);

                for (int i = 0; i < count; ++i) {
                    const int bw = boxes[i].x2 - boxes[i].x1;
                    const int bh = boxes[i].y2 - boxes[i].y1;
                    int mx = bw / 4;
                    int top_margin = bh / 4;
                    int bottom_margin = bh / 10;
                    if (mx < 18) mx = 18;
                    if (top_margin < 28) top_margin = 28;
                    if (bottom_margin < 12) bottom_margin = 12;
                    if (mx > 70) mx = 70;
                    if (top_margin > 90) top_margin = 90;
                    if (bottom_margin > 35) bottom_margin = 35;

                    int draw_x1 = boxes[i].x1 - mx;
                    int draw_y1 = boxes[i].y1 - top_margin;
                    int draw_x2 = boxes[i].x2 + mx;
                    int draw_y2 = boxes[i].y2 + bottom_margin;
                    if (draw_x1 < 0) draw_x1 = 0;
                    if (draw_y1 < 0) draw_y1 = 0;
                    if (draw_x2 > width) draw_x2 = width;
                    if (draw_y2 > height) draw_y2 = height;

                    const int on_top_bottom =
                        (y >= draw_y1 && y < draw_y1 + 4) ||
                        (y >= draw_y2 - 4 && y < draw_y2);
                    const int on_left_right =
                        (x >= draw_x1 && x < draw_x1 + 4) ||
                        (x >= draw_x2 - 4 && x < draw_x2);
                    if (((x >= draw_x1 && x < draw_x2) && on_top_bottom) ||
                        ((y >= draw_y1 && y < draw_y2) && on_left_right)) {
#if BOX_COLOR == BOX_COLOR_RED
                        b = 0x00; g = 0x00; r = 0xff;
#elif BOX_COLOR == BOX_COLOR_BLUE
                        b = 0xff; g = 0x00; r = 0x00;
#elif BOX_COLOR == BOX_COLOR_GREEN
                        b = 0x00; g = 0xff; r = 0x00;
#else
#error "BOX_COLOR must be BOX_COLOR_RED, BOX_COLOR_BLUE, or BOX_COLOR_GREEN"
#endif
                    }

                    int lx = boxes[i].x1;
                    int ly = boxes[i].y1 - 34;
                    if (ly < 0) ly = boxes[i].y1 + 4;
                    if (x >= lx && x < lx + 16 && y >= ly && y < ly + 32) {
                        if (digit_glyph_bit(labels[i], y - ly, x - lx)) {
                            b = 0x00;
                            g = 0x00;
                            r = 0xff;
                        }
                    }
                }
                p = make_pixel(b, g, r);
            }
            out_frame[idx] = p;
        }
    }
}

void net_top(volatile DDR_PIXEL *in_frame,
             volatile DDR_PIXEL *out_frame,
             volatile unsigned char *gray_buf,
             volatile unsigned char *seen_buf,
             volatile unsigned int *queue_buf,
             int width,
             int height,
             int min_pixels,
             int& digit_count,
             int& digit_out)
{
#pragma HLS INTERFACE m_axi port=in_frame  offset=slave bundle=gmem0 depth=2181974
#pragma HLS INTERFACE m_axi port=out_frame offset=slave bundle=gmem1 depth=2181974
#pragma HLS INTERFACE m_axi port=gray_buf  offset=slave bundle=gmem2 depth=2181974
#pragma HLS INTERFACE m_axi port=seen_buf  offset=slave bundle=gmem3 depth=2181974
#pragma HLS INTERFACE m_axi port=queue_buf offset=slave bundle=gmem4 depth=2181974
#pragma HLS INTERFACE s_axilite port=in_frame
#pragma HLS INTERFACE s_axilite port=out_frame
#pragma HLS INTERFACE s_axilite port=gray_buf
#pragma HLS INTERFACE s_axilite port=seen_buf
#pragma HLS INTERFACE s_axilite port=queue_buf
#pragma HLS INTERFACE s_axilite port=width
#pragma HLS INTERFACE s_axilite port=height
#pragma HLS INTERFACE s_axilite port=min_pixels
#pragma HLS INTERFACE s_axilite port=digit_count
#pragma HLS INTERFACE s_axilite port=digit_out
#pragma HLS INTERFACE s_axilite port=return

    if (width <= 0 || height <= 0 || width > MAX_WIDTH || height > MAX_HEIGHT) {
        digit_count = 0;
        digit_out = -1;
        return;
    }

    int min_value = 255;
    int max_value = 0;
    DigitBox boxes[MAX_DIGITS];
    int labels[MAX_DIGITS];

    prepare_gray_and_seen(in_frame, gray_buf, seen_buf, width, height, min_value, max_value);
    const int threshold = choose_threshold(min_value, max_value);
    const int count = find_digit_components(gray_buf, seen_buf, queue_buf,
                                            width, height, threshold, min_pixels, boxes);

    printf("threshold=%d digit_count=%d\n", threshold, count);
    printf("recognized:");
    for (int i = 0; i < MAX_DIGITS; ++i) {
        labels[i] = -1;
        if (i < count) {
            float input_pix[784];
            float scores[10];
            component_to_28x28(gray_buf, boxes[i], threshold, input_pix);
            labels[i] = predict_digit(input_pix, scores);
            printf(" %d", labels[i]);
        }
    }
    printf("\n");

    if (count == 10) {
        const int expected[10] = {4, 5, 3, 0, 7, 6, 2, 1, 9, 8};
        int correct = 0;
        for (int i = 0; i < 10; ++i) {
            if (labels[i] == expected[i]) {
                ++correct;
            }
        }
        printf("test.jpg accuracy=%d/10 %.1f%%\n", correct, 10.0f * correct);
    }

    draw_frame(in_frame, out_frame, labels, boxes, count, width, height);
    digit_count = count;
    digit_out = (count > 0) ? labels[0] : -1;
}
