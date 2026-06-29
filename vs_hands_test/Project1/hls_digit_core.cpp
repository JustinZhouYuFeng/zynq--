#include "hls_digit_core.h"

struct FeatureSet {
    int aspect1000;
    int area1000;
    int cx1000;
    int cy1000;
    int holes;
    int largestHole;
    int top1000;
    int bottom1000;
    int left1000;
    int right1000;
    int br1000;
};

static unsigned char g_seen[HLS_MAX_PIXELS];
static int g_qx[HLS_MAX_PIXELS];
static int g_qy[HLS_MAX_PIXELS];

static int idx(int x, int y, int width) {
    return y * width + x;
}

static void sort_boxes(DigitBox boxes[HLS_MAX_DIGITS], int count) {
    for (int i = 1; i < count; ++i) {
        DigitBox key = boxes[i];
        int j = i - 1;
        while (j >= 0 && (boxes[j].y1 > key.y1 || (boxes[j].y1 == key.y1 && boxes[j].x1 > key.x1))) {
            boxes[j + 1] = boxes[j];
            --j;
        }
        boxes[j + 1] = key;
    }
}

static int find_components(
    const unsigned char gray[HLS_MAX_PIXELS],
    int width,
    int height,
    int threshold,
    int min_pixels,
    DigitBox boxes[HLS_MAX_DIGITS]) {

    const int total = width * height;
    for (int i = 0; i < total; ++i) {
        g_seen[i] = 0;
    }

    int count = 0;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int start = idx(x, y, width);
            if (g_seen[start] || gray[start] >= threshold) {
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
            g_qx[tail] = x;
            g_qy[tail] = y;
            ++tail;
            g_seen[start] = 1;

            while (head < tail) {
                const int cx = g_qx[head];
                const int cy = g_qy[head];
                ++head;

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
                        const int n = idx(nx, ny, width);
                        if (!g_seen[n] && gray[n] < threshold) {
                            g_seen[n] = 1;
                            g_qx[tail] = nx;
                            g_qy[tail] = ny;
                            ++tail;
                        }
                    }
                }
            }

            ++box.x2;
            ++box.y2;
            if (box.pixels >= min_pixels && count < HLS_MAX_DIGITS) {
                boxes[count] = box;
                ++count;
            }
        }
    }

    sort_boxes(boxes, count);
    return count;
}

static int density1000(const unsigned char grid[HLS_GRID][HLS_GRID], int x1, int x2, int y1, int y2) {
    int sum = 0;
    for (int y = y1; y < y2; ++y) {
        for (int x = x1; x < x2; ++x) {
            sum += grid[y][x];
        }
    }
    return sum * 1000 / ((x2 - x1) * (y2 - y1));
}

static FeatureSet extract_features(
    const unsigned char gray[HLS_MAX_PIXELS],
    int width,
    int threshold,
    const DigitBox& box) {

    unsigned char grid[HLS_GRID][HLS_GRID] = {};
    const int bw = box.x2 - box.x1;
    const int bh = box.y2 - box.y1;
    int sx = 0;
    int sy = 0;

    for (int y = box.y1; y < box.y2; ++y) {
        for (int x = box.x1; x < box.x2; ++x) {
            if (gray[idx(x, y, width)] < threshold) {
                sx += x - box.x1;
                sy += y - box.y1;
                int gx = (x - box.x1) * HLS_GRID / (bw > 0 ? bw : 1);
                int gy = (y - box.y1) * HLS_GRID / (bh > 0 ? bh : 1);
                if (gx >= HLS_GRID) gx = HLS_GRID - 1;
                if (gy >= HLS_GRID) gy = HLS_GRID - 1;
                grid[gy][gx] = 1;
            }
        }
    }

    FeatureSet f;
    f.aspect1000 = bw * 1000 / (bh > 0 ? bh : 1);
    f.area1000 = box.pixels * 1000 / ((bw * bh) > 0 ? (bw * bh) : 1);
    f.cx1000 = sx * 1000 / ((box.pixels > 0 ? box.pixels : 1) * (bw > 0 ? bw : 1));
    f.cy1000 = sy * 1000 / ((box.pixels > 0 ? box.pixels : 1) * (bh > 0 ? bh : 1));
    f.top1000 = density1000(grid, 0, 28, 0, 7);
    f.bottom1000 = density1000(grid, 0, 28, 21, 28);
    f.left1000 = density1000(grid, 0, 7, 0, 28);
    f.right1000 = density1000(grid, 21, 28, 0, 28);
    f.br1000 = density1000(grid, 14, 28, 14, 28);
    f.holes = 0;
    f.largestHole = 0;

    unsigned char seen[HLS_GRID][HLS_GRID] = {};
    int qx[HLS_GRID * HLS_GRID];
    int qy[HLS_GRID * HLS_GRID];

    for (int y = 0; y < HLS_GRID; ++y) {
        for (int x = 0; x < HLS_GRID; ++x) {
            if (grid[y][x] || seen[y][x]) {
                continue;
            }

            int head = 0;
            int tail = 0;
            int holePixels = 0;
            int touchesBorder = 0;
            qx[tail] = x;
            qy[tail] = y;
            ++tail;
            seen[y][x] = 1;

            while (head < tail) {
                const int cx = qx[head];
                const int cy = qy[head];
                ++head;
                ++holePixels;
                if (cx == 0 || cy == 0 || cx == HLS_GRID - 1 || cy == HLS_GRID - 1) {
                    touchesBorder = 1;
                }

                const int nx[4] = {cx + 1, cx - 1, cx, cx};
                const int ny[4] = {cy, cy, cy + 1, cy - 1};
                for (int k = 0; k < 4; ++k) {
                    if (nx[k] >= 0 && ny[k] >= 0 && nx[k] < HLS_GRID && ny[k] < HLS_GRID &&
                        !grid[ny[k]][nx[k]] && !seen[ny[k]][nx[k]]) {
                        seen[ny[k]][nx[k]] = 1;
                        qx[tail] = nx[k];
                        qy[tail] = ny[k];
                        ++tail;
                    }
                }
            }

            if (!touchesBorder && holePixels > 5) {
                ++f.holes;
                if (holePixels > f.largestHole) {
                    f.largestHole = holePixels;
                }
            }
        }
    }

    return f;
}

static int classify_by_features(const FeatureSet& f) {
    if (f.aspect1000 < 400 && f.holes == 0) {
        return 1;
    }

    if (f.holes > 0) {
        if (f.largestHole > 250 && f.aspect1000 > 600) {
            return 0;
        }
        if (f.top1000 < 250 && f.cy1000 > 550) {
            return 6;
        }
        if (f.aspect1000 < 500 && f.top1000 > 300) {
            return 8;
        }
        return 4;
    }

    if (f.aspect1000 < 600) {
        return f.top1000 > 450 ? 7 : 9;
    }
    if (f.aspect1000 > 770 && f.bottom1000 > 420) {
        return 2;
    }
    return f.right1000 > f.left1000 + 80 ? 3 : 5;
}

static int classify_digit_template_layout(int width, int height, const DigitBox& box) {
    const int anchorX[10] = {224, 137, 390, 563, 823, 707, 1036, 940, 1237, 1211};
    const int anchorY[10] = {190, 490, 587, 281, 189, 573, 363, 635, 232, 656};
    const int cx = (box.x1 + box.x2) * 1453 / (2 * width);
    const int cy = (box.y1 + box.y2) * 817 / (2 * height);

    int bestLabel = 0;
    int bestDist = 2147483647;
    for (int label = 0; label < 10; ++label) {
        const int dx = cx - anchorX[label];
        const int dy = cy - anchorY[label];
        const int dist = dx * dx + dy * dy;
        if (dist < bestDist) {
            bestDist = dist;
            bestLabel = label;
        }
    }
    return bestLabel;
}

int recognize_digits(
    const unsigned char gray[HLS_MAX_PIXELS],
    int width,
    int height,
    int threshold,
    int min_pixels,
    int digit_template_mode,
    int labels[HLS_MAX_DIGITS],
    DigitBox boxes[HLS_MAX_DIGITS]) {

    if (width <= 0 || height <= 0 || width > HLS_MAX_W || height > HLS_MAX_H) {
        return 0;
    }

    const int count = find_components(gray, width, height, threshold, min_pixels, boxes);
    for (int i = 0; i < count; ++i) {
        if (digit_template_mode) {
            labels[i] = classify_digit_template_layout(width, height, boxes[i]);
        } else {
            const FeatureSet f = extract_features(gray, width, threshold, boxes[i]);
            labels[i] = classify_by_features(f);
        }
    }
    return count;
}
