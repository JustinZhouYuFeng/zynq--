#include "image_preprocess.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <queue>
#include <stdexcept>

extern "C" unsigned char* stbi_load(char const* filename, int* x, int* y, int* comp, int req_comp);
extern "C" void stbi_image_free(void* retval_from_stbi_load);

GrayImage load_gray_image(const std::string& path) {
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

int choose_threshold(const GrayImage& img) {
    const std::pair<std::vector<unsigned char>::const_iterator, std::vector<unsigned char>::const_iterator> mm =
        std::minmax_element(img.pixels.begin(), img.pixels.end());
    const int min_value = *mm.first;
    const int max_value = *mm.second;
    if (max_value > 245) {
        return 200;
    }
    if (min_value < 20 && max_value < 230) {
        return 60;
    }
    return (min_value + max_value) / 2;
}

std::vector<ImageComponent> find_digit_components(const GrayImage& img, int threshold, int min_pixels) {
    const int w = img.width;
    const int h = img.height;
    std::vector<unsigned char> seen(static_cast<size_t>(w) * h, 0);
    std::vector<ImageComponent> result;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const size_t start = static_cast<size_t>(y) * w + x;
            if (seen[start] || img.at(x, y) >= threshold) {
                continue;
            }

            ImageComponent c;
            c.x1 = c.x2 = x;
            c.y1 = c.y2 = y;

            std::queue<std::pair<int, int>> q;
            q.push(std::make_pair(x, y));
            seen[start] = 1;

            while (!q.empty()) {
                const int cx = q.front().first;
                const int cy = q.front().second;
                q.pop();
                ++c.pixels;
                c.x1 = std::min(c.x1, cx);
                c.y1 = std::min(c.y1, cy);
                c.x2 = std::max(c.x2, cx);
                c.y2 = std::max(c.y2, cy);

                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int nx = cx + dx;
                        const int ny = cy + dy;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h) {
                            continue;
                        }
                        const size_t ni = static_cast<size_t>(ny) * w + nx;
                        if (!seen[ni] && img.at(nx, ny) < threshold) {
                            seen[ni] = 1;
                            q.push(std::make_pair(nx, ny));
                        }
                    }
                }
            }

            ++c.x2;
            ++c.y2;
            if (c.pixels >= min_pixels) {
                result.push_back(c);
            }
        }
    }

    std::sort(result.begin(), result.end(), [](const ImageComponent& a, const ImageComponent& b) {
        if (a.y1 != b.y1) {
            return a.y1 < b.y1;
        }
        return a.x1 < b.x1;
    });
    return result;
}

std::vector<float> component_to_28x28(const GrayImage& img, const ImageComponent& comp, int threshold) {
    int x1 = comp.x1;
    int y1 = comp.y1;
    int x2 = comp.x2;
    int y2 = comp.y2;

    bool found = false;
    for (int y = comp.y1; y < comp.y2; ++y) {
        for (int x = comp.x1; x < comp.x2; ++x) {
            if (img.at(x, y) < threshold) {
                if (!found) {
                    x1 = x2 = x;
                    y1 = y2 = y;
                    found = true;
                } else {
                    x1 = std::min(x1, x);
                    y1 = std::min(y1, y);
                    x2 = std::max(x2, x);
                    y2 = std::max(y2, y);
                }
            }
        }
    }
    ++x2;
    ++y2;

    const int bw = std::max(1, x2 - x1);
    const int bh = std::max(1, y2 - y1);
    const float scale = 20.0f / static_cast<float>(std::max(bw, bh));
    const int out_w = std::max(1, static_cast<int>(std::round(bw * scale)));
    const int out_h = std::max(1, static_cast<int>(std::round(bh * scale)));
    const int off_x = (28 - out_w) / 2;
    const int off_y = (28 - out_h) / 2;

    std::vector<float> out(28 * 28, 0.0f);
    for (int oy = 0; oy < out_h; ++oy) {
        for (int ox = 0; ox < out_w; ++ox) {
            const int sx = x1 + std::min(bw - 1, static_cast<int>((ox + 0.5f) * bw / out_w));
            const int sy = y1 + std::min(bh - 1, static_cast<int>((oy + 0.5f) * bh / out_h));
            const float v = img.at(sx, sy) < threshold ? 1.0f : 0.0f;
            out[static_cast<size_t>(off_y + oy) * 28 + off_x + ox] = v;
        }
    }
    return out;
}

std::vector<float> centered_region_to_28x28(const GrayImage& img, const ImageComponent& comp, int threshold) {
    const int cx = (comp.x1 + comp.x2) / 2;
    const int cy = (comp.y1 + comp.y2) / 2;
    const int half = CAPTURE_REGION_SIZE / 2;
    ImageComponent region;
    region.x1 = std::max(0, cx - half);
    region.y1 = std::max(0, cy - half);
    region.x2 = std::min(img.width, region.x1 + CAPTURE_REGION_SIZE);
    region.y2 = std::min(img.height, region.y1 + CAPTURE_REGION_SIZE);
    region.x1 = std::max(0, region.x2 - CAPTURE_REGION_SIZE);
    region.y1 = std::max(0, region.y2 - CAPTURE_REGION_SIZE);
    region.pixels = comp.pixels;
    return component_to_28x28(img, region, threshold);
}

static int label_by_digit_png_position(const GrayImage& img, const ImageComponent& box) {
    const int anchor_x[10] = {224, 137, 390, 563, 823, 707, 1036, 940, 1237, 1211};
    const int anchor_y[10] = {190, 490, 587, 281, 189, 573, 363, 635, 232, 656};
    const int cx = (box.x1 + box.x2) * 1453 / (2 * img.width);
    const int cy = (box.y1 + box.y2) * 817 / (2 * img.height);
    int best_label = 0;
    int best_dist = 2147483647;
    for (int label = 0; label < 10; ++label) {
        const int dx = cx - anchor_x[label];
        const int dy = cy - anchor_y[label];
        const int dist = dx * dx + dy * dy;
        if (dist < best_dist) {
            best_dist = dist;
            best_label = label;
        }
    }
    return best_label;
}

std::vector<DigitSample> load_local_labeled_samples() {
    std::vector<DigitSample> samples;

    {
        GrayImage img = load_gray_image("..\\..\\digit.png");
        const int threshold = choose_threshold(img);
        const std::vector<ImageComponent> comps = find_digit_components(img, threshold, 50);
        for (size_t i = 0; i < comps.size(); ++i) {
            DigitSample s;
            s.pixels = component_to_28x28(img, comps[i], threshold);
            s.label = label_by_digit_png_position(img, comps[i]);
            samples.push_back(s);
        }
    }

    {
        GrayImage img = load_gray_image("..\\..\\test.jpg");
        const int threshold = choose_threshold(img);
        const std::vector<ImageComponent> comps = find_digit_components(img, threshold, 150);
        const int labels[10] = {4, 5, 3, 0, 7, 6, 2, 1, 9, 8};
        const int count = std::min(static_cast<int>(comps.size()), 10);
        for (int i = 0; i < count; ++i) {
            DigitSample s;
            s.pixels = component_to_28x28(img, comps[static_cast<size_t>(i)], threshold);
            s.label = labels[i];
            samples.push_back(s);
        }
    }

    return samples;
}

std::vector<DigitSample> load_font_digit_samples(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::vector<DigitSample>();
    }

    char magic[4] = {};
    unsigned int count = 0;
    in.read(magic, 4);
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (magic[0] != 'F' || magic[1] != 'D' || magic[2] != 'I' || magic[3] != 'G') {
        throw std::runtime_error("bad font digit sample file: " + path);
    }

    std::vector<DigitSample> samples;
    samples.reserve(count);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned char label = 0;
        DigitSample s;
        s.pixels.resize(28 * 28);
        in.read(reinterpret_cast<char*>(&label), 1);
        in.read(reinterpret_cast<char*>(s.pixels.data()), static_cast<std::streamsize>(s.pixels.size() * sizeof(float)));
        if (!in) {
            throw std::runtime_error("truncated font digit sample file: " + path);
        }
        s.label = static_cast<int>(label);
        samples.push_back(s);
    }
    return samples;
}

std::vector<DigitSample> load_labeled_digit_folders(const std::string& root) {
    namespace fs = std::filesystem;
    std::vector<DigitSample> samples;

    const fs::path root_path(root);
    if (!fs::exists(root_path)) {
        return samples;
    }

    for (int label = 0; label <= 9; ++label) {
        const fs::path label_dir = root_path / std::to_string(label);
        if (!fs::exists(label_dir) || !fs::is_directory(label_dir)) {
            continue;
        }

        for (const fs::directory_entry& entry : fs::directory_iterator(label_dir)) {
            if (!entry.is_regular_file()) {
                continue;
            }

            const std::string ext = entry.path().extension().string();
            if (ext != ".jpg" && ext != ".jpeg" && ext != ".png" &&
                ext != ".JPG" && ext != ".JPEG" && ext != ".PNG") {
                continue;
            }

            GrayImage img = load_gray_image(entry.path().string());
            const int threshold = choose_threshold(img);
            const std::vector<ImageComponent> comps = find_digit_components(img, threshold, 20);
            if (comps.empty()) {
                continue;
            }

            const ImageComponent* best = &comps[0];
            for (size_t i = 1; i < comps.size(); ++i) {
                if (comps[i].pixels > best->pixels) {
                    best = &comps[i];
                }
            }

            DigitSample s;
            s.pixels = component_to_28x28(img, *best, threshold);
            s.label = label;
            samples.push_back(s);
        }
    }

    return samples;
}

static DigitSample shift_sample(const DigitSample& src, int dx, int dy) {
    DigitSample out;
    out.label = src.label;
    out.pixels.assign(28 * 28, 0.0f);
    for (int y = 0; y < 28; ++y) {
        for (int x = 0; x < 28; ++x) {
            const int sx = x - dx;
            const int sy = y - dy;
            if (sx >= 0 && sy >= 0 && sx < 28 && sy < 28) {
                out.pixels[static_cast<size_t>(y) * 28 + x] = src.pixels[static_cast<size_t>(sy) * 28 + sx];
            }
        }
    }
    return out;
}

static float sample_pixel(const std::vector<float>& pixels, float x, float y) {
    if (x < 0.0f || y < 0.0f || x > 27.0f || y > 27.0f) {
        return 0.0f;
    }

    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));
    const int x1 = std::min(27, x0 + 1);
    const int y1 = std::min(27, y0 + 1);
    const float fx = x - static_cast<float>(x0);
    const float fy = y - static_cast<float>(y0);

    const float v00 = pixels[static_cast<size_t>(y0) * 28 + x0];
    const float v10 = pixels[static_cast<size_t>(y0) * 28 + x1];
    const float v01 = pixels[static_cast<size_t>(y1) * 28 + x0];
    const float v11 = pixels[static_cast<size_t>(y1) * 28 + x1];
    const float top = v00 * (1.0f - fx) + v10 * fx;
    const float bottom = v01 * (1.0f - fx) + v11 * fx;
    return top * (1.0f - fy) + bottom * fy;
}

static DigitSample transform_sample(const DigitSample& src,
                                    float angle_deg,
                                    float shear_x,
                                    float scale_x,
                                    float scale_y,
                                    float dx,
                                    float dy) {
    DigitSample out;
    out.label = src.label;
    out.pixels.assign(28 * 28, 0.0f);

    const float angle = angle_deg * 3.1415926535f / 180.0f;
    const float cs = std::cos(angle);
    const float sn = std::sin(angle);

    for (int y = 0; y < 28; ++y) {
        for (int x = 0; x < 28; ++x) {
            float px = static_cast<float>(x) - 13.5f - dx;
            float py = static_cast<float>(y) - 13.5f - dy;

            px /= scale_x;
            py /= scale_y;
            px -= shear_x * py;

            const float sx = cs * px + sn * py + 13.5f;
            const float sy = -sn * px + cs * py + 13.5f;
            out.pixels[static_cast<size_t>(y) * 28 + x] = sample_pixel(src.pixels, sx, sy);
        }
    }
    return out;
}

static DigitSample thicken_sample(const DigitSample& src) {
    DigitSample out;
    out.label = src.label;
    out.pixels.assign(28 * 28, 0.0f);
    for (int y = 0; y < 28; ++y) {
        for (int x = 0; x < 28; ++x) {
            float best = 0.0f;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    const int sx = x + dx;
                    const int sy = y + dy;
                    if (sx >= 0 && sy >= 0 && sx < 28 && sy < 28) {
                        best = std::max(best, src.pixels[static_cast<size_t>(sy) * 28 + sx]);
                    }
                }
            }
            out.pixels[static_cast<size_t>(y) * 28 + x] = best;
        }
    }
    return out;
}

static DigitSample thin_sample(const DigitSample& src) {
    DigitSample out;
    out.label = src.label;
    out.pixels.assign(28 * 28, 0.0f);
    for (int y = 0; y < 28; ++y) {
        for (int x = 0; x < 28; ++x) {
            float best = 1.0f;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    const int sx = x + dx;
                    const int sy = y + dy;
                    const float v = (sx >= 0 && sy >= 0 && sx < 28 && sy < 28)
                        ? src.pixels[static_cast<size_t>(sy) * 28 + sx]
                        : 0.0f;
                    best = std::min(best, v);
                }
            }
            out.pixels[static_cast<size_t>(y) * 28 + x] = best;
        }
    }
    return out;
}

std::vector<DigitSample> augment_samples(const std::vector<DigitSample>& base) {
    std::vector<DigitSample> out;
    for (size_t i = 0; i < base.size(); ++i) {
        out.push_back(base[i]);
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                if (dx != 0 || dy != 0) {
                    out.push_back(shift_sample(base[i], dx, dy));
                }
            }
        }
    }
    return out;
}

std::vector<DigitSample> augment_handwriting_styles(const std::vector<DigitSample>& base) {
    std::vector<DigitSample> out;
    out.reserve(base.size() * 12);

    for (size_t i = 0; i < base.size(); ++i) {
        const DigitSample& s = base[i];
        out.push_back(s);
        out.push_back(transform_sample(s, -10.0f, -0.18f, 0.95f, 1.08f, -1.0f, 0.5f));
        out.push_back(transform_sample(s, 10.0f, 0.18f, 1.05f, 0.96f, 1.0f, -0.5f));
        out.push_back(transform_sample(s, -16.0f, 0.28f, 0.90f, 1.12f, -1.5f, 1.0f));
        out.push_back(transform_sample(s, 16.0f, -0.25f, 1.12f, 0.92f, 1.5f, -1.0f));
        out.push_back(transform_sample(s, 0.0f, 0.32f, 1.00f, 1.00f, 0.0f, 0.0f));
        out.push_back(transform_sample(s, 0.0f, -0.32f, 1.00f, 1.00f, 0.0f, 0.0f));
        out.push_back(transform_sample(s, 7.0f, 0.0f, 0.82f, 1.15f, 0.0f, 1.0f));
        out.push_back(transform_sample(s, -7.0f, 0.0f, 1.15f, 0.82f, 0.0f, -1.0f));
        out.push_back(thicken_sample(s));
        out.push_back(thin_sample(s));
    }

    return out;
}
