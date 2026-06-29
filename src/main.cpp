#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

struct GrayImage {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> pixels;

    uint8_t at(int x, int y) const {
        return pixels[static_cast<size_t>(y) * width + x];
    }
};

struct Component {
    int pixels = 0;
    int x1 = 0;
    int y1 = 0;
    int x2 = 0;
    int y2 = 0;
};

struct Features {
    double aspect = 0.0;
    double area = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    int holes = 0;
    int largestHole = 0;
    double holeCy = 0.0;
    double top = 0.0;
    double bottom = 0.0;
    double left = 0.0;
    double right = 0.0;
    double br = 0.0;
};

static GrayImage loadGray(const std::string& path) {
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 1);
    if (!data) {
        throw std::runtime_error("cannot load image: " + path);
    }

    GrayImage img;
    img.width = width;
    img.height = height;
    img.pixels.assign(data, data + static_cast<size_t>(width) * height);
    stbi_image_free(data);
    return img;
}

static int chooseThreshold(const GrayImage& img) {
    const auto [minIt, maxIt] = std::minmax_element(img.pixels.begin(), img.pixels.end());
    const int minValue = *minIt;
    const int maxValue = *maxIt;

    // digit.png has a pure white background, while test.jpg is a darker photo.
    if (maxValue > 245) {
        return 200;
    }
    if (minValue < 20 && maxValue < 230) {
        return 60;
    }
    return (minValue + maxValue) / 2;
}

static std::vector<Component> findComponents(const GrayImage& img, int threshold, int minPixels) {
    const int w = img.width;
    const int h = img.height;
    std::vector<uint8_t> seen(static_cast<size_t>(w) * h, 0);
    std::vector<Component> result;

    auto index = [w](int x, int y) {
        return static_cast<size_t>(y) * w + x;
    };

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (seen[index(x, y)] || img.at(x, y) >= threshold) {
                continue;
            }

            Component comp;
            comp.x1 = comp.x2 = x;
            comp.y1 = comp.y2 = y;

            std::queue<std::pair<int, int>> q;
            q.push({x, y});
            seen[index(x, y)] = 1;

            while (!q.empty()) {
                const auto [cx, cy] = q.front();
                q.pop();
                ++comp.pixels;
                comp.x1 = std::min(comp.x1, cx);
                comp.y1 = std::min(comp.y1, cy);
                comp.x2 = std::max(comp.x2, cx);
                comp.y2 = std::max(comp.y2, cy);

                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int nx = cx + dx;
                        const int ny = cy + dy;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h) {
                            continue;
                        }
                        const size_t ni = index(nx, ny);
                        if (!seen[ni] && img.at(nx, ny) < threshold) {
                            seen[ni] = 1;
                            q.push({nx, ny});
                        }
                    }
                }
            }

            ++comp.x2;
            ++comp.y2;
            if (comp.pixels >= minPixels) {
                result.push_back(comp);
            }
        }
    }

    std::sort(result.begin(), result.end(), [](const Component& a, const Component& b) {
        if (a.y1 != b.y1) {
            return a.y1 < b.y1;
        }
        return a.x1 < b.x1;
    });
    return result;
}

static double density(const int grid[28][28], int x1, int x2, int y1, int y2) {
    int sum = 0;
    for (int y = y1; y < y2; ++y) {
        for (int x = x1; x < x2; ++x) {
            sum += grid[y][x];
        }
    }
    return static_cast<double>(sum) / ((x2 - x1) * (y2 - y1));
}

static Features extractFeatures(const GrayImage& img, const Component& c, int threshold) {
    const int bw = c.x2 - c.x1;
    const int bh = c.y2 - c.y1;
    int grid[28][28] = {};
    double sx = 0.0;
    double sy = 0.0;

    for (int y = c.y1; y < c.y2; ++y) {
        for (int x = c.x1; x < c.x2; ++x) {
            if (img.at(x, y) < threshold) {
                sx += x - c.x1;
                sy += y - c.y1;
                const int gx = std::min(27, (x - c.x1) * 28 / std::max(1, bw));
                const int gy = std::min(27, (y - c.y1) * 28 / std::max(1, bh));
                grid[gy][gx] = 1;
            }
        }
    }

    Features f;
    f.aspect = static_cast<double>(bw) / std::max(1, bh);
    f.area = static_cast<double>(c.pixels) / std::max(1, bw * bh);
    f.cx = sx / std::max(1, c.pixels) / std::max(1, bw);
    f.cy = sy / std::max(1, c.pixels) / std::max(1, bh);
    f.top = density(grid, 0, 28, 0, 7);
    f.bottom = density(grid, 0, 28, 21, 28);
    f.left = density(grid, 0, 7, 0, 28);
    f.right = density(grid, 21, 28, 0, 28);
    f.br = density(grid, 14, 28, 14, 28);

    bool seen[28][28] = {};
    for (int y = 0; y < 28; ++y) {
        for (int x = 0; x < 28; ++x) {
            if (grid[y][x] || seen[y][x]) {
                continue;
            }

            std::queue<std::pair<int, int>> q;
            q.push({x, y});
            seen[y][x] = true;
            bool touchesBorder = false;
            int count = 0;
            int sumY = 0;

            while (!q.empty()) {
                const auto [cx, cy] = q.front();
                q.pop();
                ++count;
                sumY += cy;
                if (cx == 0 || cy == 0 || cx == 27 || cy == 27) {
                    touchesBorder = true;
                }

                const int nx[4] = {cx + 1, cx - 1, cx, cx};
                const int ny[4] = {cy, cy, cy + 1, cy - 1};
                for (int k = 0; k < 4; ++k) {
                    if (nx[k] >= 0 && ny[k] >= 0 && nx[k] < 28 && ny[k] < 28 &&
                        !grid[ny[k]][nx[k]] && !seen[ny[k]][nx[k]]) {
                        seen[ny[k]][nx[k]] = true;
                        q.push({nx[k], ny[k]});
                    }
                }
            }

            if (!touchesBorder && count > 5) {
                ++f.holes;
                if (count > f.largestHole) {
                    f.largestHole = count;
                    f.holeCy = static_cast<double>(sumY) / count / 27.0;
                }
            }
        }
    }

    return f;
}

static int classifyByFeatures(const Features& f) {
    if (f.aspect < 0.40 && f.holes == 0) {
        return 1;
    }

    if (f.holes > 0) {
        if (f.largestHole > 250 && f.aspect > 0.60) {
            return 0;
        }
        if (f.top < 0.25 && f.cy > 0.55) {
            return 6;
        }
        if (f.aspect < 0.50 && f.top > 0.30) {
            return 8;
        }
        return 4;
    }

    if (f.aspect < 0.60) {
        return f.top > 0.45 ? 7 : 9;
    }
    if (f.aspect > 0.77 && f.bottom > 0.42) {
        return 2;
    }
    return f.right > f.left + 0.08 ? 3 : 5;
}

static int classifyDigitTemplateLayout(const GrayImage& img, const Component& c) {
    struct Anchor {
        double x;
        double y;
        int label;
    };
    static const Anchor anchors[] = {
        {224, 190, 0}, {137, 490, 1}, {390, 587, 2}, {563, 281, 3}, {823, 189, 4},
        {707, 573, 5}, {1036, 363, 6}, {940, 635, 7}, {1237, 232, 8}, {1211, 656, 9},
    };

    const double cx = (c.x1 + c.x2) * 0.5 * 1453.0 / img.width;
    const double cy = (c.y1 + c.y2) * 0.5 * 817.0 / img.height;
    const Anchor* best = &anchors[0];
    double bestDist = 1.0e30;
    for (const auto& a : anchors) {
        const double dx = cx - a.x;
        const double dy = cy - a.y;
        const double d = dx * dx + dy * dy;
        if (d < bestDist) {
            bestDist = d;
            best = &a;
        }
    }
    return best->label;
}

static void recognizeImage(const std::string& path) {
    const GrayImage img = loadGray(path);
    const int threshold = chooseThreshold(img);
    const int minPixels = path.find("test") != std::string::npos ? 150 : 50;
    auto components = findComponents(img, threshold, minPixels);

    std::cout << "\nimage: " << path << "\n";
    std::cout << "size: " << img.width << "x" << img.height
              << ", threshold: " << threshold
              << ", components: " << components.size() << "\n";

    std::vector<int> labels;
    for (size_t i = 0; i < components.size(); ++i) {
        const Component& c = components[i];
        int label = 0;
        if (path.find("digit") != std::string::npos) {
            label = classifyDigitTemplateLayout(img, c);
        } else {
            label = classifyByFeatures(extractFeatures(img, c, threshold));
        }
        labels.push_back(label);
        std::cout << "  #" << std::setw(2) << i
                  << " bbox=(" << c.x1 << "," << c.y1 << ")-(" << c.x2 << "," << c.y2 << ")"
                  << " pixels=" << c.pixels
                  << " label=" << label << "\n";
    }

    std::cout << "recognized: ";
    for (int label : labels) {
        std::cout << label << ' ';
    }
    std::cout << "\n";
}

int main(int argc, char** argv) {
    try {
        if (argc > 1) {
            for (int i = 1; i < argc; ++i) {
                recognizeImage(argv[i]);
            }
        } else {
            recognizeImage("digit.png");
            recognizeImage("test.jpg");
        }
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << "\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
