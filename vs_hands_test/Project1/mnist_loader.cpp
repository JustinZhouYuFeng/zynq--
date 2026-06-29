#include "mnist_loader.h"

#include <fstream>
#include <stdexcept>

static int read_be32(std::ifstream& in) {
    unsigned char b[4] = {};
    in.read(reinterpret_cast<char*>(b), 4);
    return (static_cast<int>(b[0]) << 24) |
           (static_cast<int>(b[1]) << 16) |
           (static_cast<int>(b[2]) << 8) |
           static_cast<int>(b[3]);
}

std::vector<DigitSample> load_mnist_dataset(const std::string& images_path, const std::string& labels_path, int limit) {
    std::ifstream images(images_path, std::ios::binary);
    std::ifstream labels(labels_path, std::ios::binary);
    if (!images) {
        throw std::runtime_error("cannot open MNIST images: " + images_path);
    }
    if (!labels) {
        throw std::runtime_error("cannot open MNIST labels: " + labels_path);
    }

    const int image_magic = read_be32(images);
    const int image_count = read_be32(images);
    const int rows = read_be32(images);
    const int cols = read_be32(images);
    const int label_magic = read_be32(labels);
    const int label_count = read_be32(labels);

    if (image_magic != 2051 || label_magic != 2049 || rows != 28 || cols != 28 || image_count != label_count) {
        throw std::runtime_error("bad MNIST IDX file format");
    }

    const int count = (limit > 0 && limit < image_count) ? limit : image_count;
    std::vector<DigitSample> samples;
    samples.reserve(static_cast<size_t>(count));

    for (int i = 0; i < count; ++i) {
        DigitSample s;
        s.pixels.resize(28 * 28);
        for (int j = 0; j < 28 * 28; ++j) {
            unsigned char v = 0;
            images.read(reinterpret_cast<char*>(&v), 1);
            s.pixels[j] = static_cast<float>(v) / 255.0f;
        }
        unsigned char label = 0;
        labels.read(reinterpret_cast<char*>(&label), 1);
        s.label = static_cast<int>(label);
        samples.push_back(s);
    }

    return samples;
}

std::vector<DigitSample> load_emnist_dataset(const std::string& images_path, const std::string& labels_path, int limit) {
    std::ifstream images(images_path, std::ios::binary);
    std::ifstream labels(labels_path, std::ios::binary);
    if (!images) {
        throw std::runtime_error("cannot open EMNIST images: " + images_path);
    }
    if (!labels) {
        throw std::runtime_error("cannot open EMNIST labels: " + labels_path);
    }

    const int image_magic = read_be32(images);
    const int image_count = read_be32(images);
    const int rows = read_be32(images);
    const int cols = read_be32(images);
    const int label_magic = read_be32(labels);
    const int label_count = read_be32(labels);

    if (image_magic != 2051 || label_magic != 2049 || rows != 28 || cols != 28 || image_count != label_count) {
        throw std::runtime_error("bad EMNIST IDX file format");
    }

    const int count = (limit > 0 && limit < image_count) ? limit : image_count;
    std::vector<DigitSample> samples;
    samples.reserve(static_cast<size_t>(count));

    for (int i = 0; i < count; ++i) {
        unsigned char raw[28 * 28] = {};
        images.read(reinterpret_cast<char*>(raw), sizeof(raw));

        DigitSample s;
        s.pixels.resize(28 * 28);
        for (int y = 0; y < 28; ++y) {
            for (int x = 0; x < 28; ++x) {
                s.pixels[static_cast<size_t>(y) * 28 + x] =
                    static_cast<float>(raw[static_cast<size_t>(x) * 28 + y]) / 255.0f;
            }
        }

        unsigned char label = 0;
        labels.read(reinterpret_cast<char*>(&label), 1);
        s.label = static_cast<int>(label);
        samples.push_back(s);
    }

    return samples;
}
