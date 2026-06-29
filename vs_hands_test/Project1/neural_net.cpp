#include "neural_net.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>

static float sigmoid(float x) {
    if (x > 20.0f) {
        return 1.0f;
    }
    if (x < -20.0f) {
        return 0.0f;
    }
    return 1.0f / (1.0f + std::exp(-x));
}

static float sigmoid_derivative_from_output(float y) {
    return y * (1.0f - y);
}

static float activate(float x) {
    switch (HIDDEN_ACTIVATION) {
    case ActivationType::Relu:
        return x > 0.0f ? x : 0.0f;
    case ActivationType::Tanh:
        return std::tanh(x);
    case ActivationType::Sigmoid:
    default:
        return sigmoid(x);
    }
}

static float activation_derivative_from_output(float y) {
    switch (HIDDEN_ACTIVATION) {
    case ActivationType::Relu:
        return y > 0.0f ? 1.0f : 0.0f;
    case ActivationType::Tanh:
        return 1.0f - y * y;
    case ActivationType::Sigmoid:
    default:
        return sigmoid_derivative_from_output(y);
    }
}

static const char* activation_name() {
    switch (HIDDEN_ACTIVATION) {
    case ActivationType::Relu:
        return "ReLU";
    case ActivationType::Tanh:
        return "Tanh";
    case ActivationType::Sigmoid:
    default:
        return "Sigmoid";
    }
}

NeuralNet::NeuralNet() {
    layer_sizes.clear();
    layer_sizes.push_back(INPUT);
    for (size_t i = 0; i < HIDDEN_LAYERS.size(); ++i) {
        layer_sizes.push_back(HIDDEN_LAYERS[i]);
    }
    layer_sizes.push_back(OUTPUT);

    weights.clear();
    biases.clear();
    for (size_t layer = 1; layer < layer_sizes.size(); ++layer) {
        const int in_count = layer_sizes[layer - 1];
        const int out_count = layer_sizes[layer];
        weights.push_back(std::vector<float>(static_cast<size_t>(in_count) * out_count, 0.0f));
        biases.push_back(std::vector<float>(out_count, 0.0f));
    }
}

std::string NeuralNet::architecture_name() const {
    std::ostringstream oss;
    for (size_t i = 0; i < layer_sizes.size(); ++i) {
        if (i > 0) {
            oss << "_";
        }
        oss << layer_sizes[i];
    }
    oss << " activation=" << activation_name();
    return oss.str();
}

void NeuralNet::randomize(unsigned int seed) {
    std::mt19937 rng(seed);
    for (size_t layer = 0; layer < weights.size(); ++layer) {
        const float stddev = std::sqrt(2.0f / static_cast<float>(layer_sizes[layer] + layer_sizes[layer + 1]));
        std::normal_distribution<float> dist(0.0f, stddev);
        for (size_t i = 0; i < weights[layer].size(); ++i) {
            weights[layer][i] = dist(rng);
        }
        std::fill(biases[layer].begin(), biases[layer].end(), 0.0f);
    }
}

std::vector<std::vector<float> > NeuralNet::forward_activations(const std::vector<float>& input) const {
    if (static_cast<int>(input.size()) != INPUT) {
        throw std::runtime_error("bad input size for neural network");
    }

    std::vector<std::vector<float> > activations;
    activations.reserve(layer_sizes.size());
    activations.push_back(input);

    for (size_t layer = 0; layer < weights.size(); ++layer) {
        const int in_count = layer_sizes[layer];
        const int out_count = layer_sizes[layer + 1];
        std::vector<float> out(out_count, 0.0f);

        for (int j = 0; j < out_count; ++j) {
            float sum = biases[layer][j];
            for (int i = 0; i < in_count; ++i) {
                sum += activations[layer][i] * weights[layer][static_cast<size_t>(i) * out_count + j];
            }
            out[j] = sum;
        }

        if (layer + 1 == weights.size()) {
            float max_logit = *std::max_element(out.begin(), out.end());
            float denom = 0.0f;
            for (int j = 0; j < out_count; ++j) {
                out[j] = std::exp(out[j] - max_logit);
                denom += out[j];
            }
            for (int j = 0; j < out_count; ++j) {
                out[j] /= denom;
            }
        } else {
            for (int j = 0; j < out_count; ++j) {
                out[j] = activate(out[j]);
            }
        }

        activations.push_back(out);
    }

    return activations;
}

void NeuralNet::train(std::vector<DigitSample>& samples, int epochs, float learning_rate) {
    if (samples.empty()) {
        throw std::runtime_error("no training samples");
    }

    std::mt19937 rng(20260603);
    std::vector<size_t> order(samples.size());
    std::iota(order.begin(), order.end(), 0);

    for (int epoch = 0; epoch < epochs; ++epoch) {
        std::shuffle(order.begin(), order.end(), rng);
        float loss_sum = 0.0f;
        int correct = 0;

        for (size_t oi = 0; oi < order.size(); ++oi) {
            const DigitSample& s = samples[order[oi]];
            std::vector<std::vector<float> > activations = forward_activations(s.pixels);
            const std::vector<float>& y = activations.back();

            int pred = 0;
            for (int k = 1; k < OUTPUT; ++k) {
                if (y[k] > y[pred]) {
                    pred = k;
                }
            }
            if (pred == s.label) {
                ++correct;
            }
            loss_sum += -std::log(std::max(1.0e-6f, y[s.label]));

            std::vector<std::vector<float> > deltas(weights.size());
            const size_t last = weights.size() - 1;
            deltas[last].assign(OUTPUT, 0.0f);
            for (int k = 0; k < OUTPUT; ++k) {
                deltas[last][k] = y[k] - (k == s.label ? 1.0f : 0.0f);
            }

            for (int layer = static_cast<int>(weights.size()) - 2; layer >= 0; --layer) {
                const int out_count = layer_sizes[static_cast<size_t>(layer) + 1];
                const int next_count = layer_sizes[static_cast<size_t>(layer) + 2];
                deltas[static_cast<size_t>(layer)].assign(out_count, 0.0f);

                for (int i = 0; i < out_count; ++i) {
                    float sum = 0.0f;
                    for (int k = 0; k < next_count; ++k) {
                        sum += deltas[static_cast<size_t>(layer) + 1][k] *
                               weights[static_cast<size_t>(layer) + 1][static_cast<size_t>(i) * next_count + k];
                    }
                    const float a = activations[static_cast<size_t>(layer) + 1][i];
                    deltas[static_cast<size_t>(layer)][i] = sum * activation_derivative_from_output(a);
                }
            }

            for (size_t layer = 0; layer < weights.size(); ++layer) {
                const int in_count = layer_sizes[layer];
                const int out_count = layer_sizes[layer + 1];
                for (int i = 0; i < in_count; ++i) {
                    const float a = activations[layer][i];
                    if (a == 0.0f) {
                        continue;
                    }
                    for (int j = 0; j < out_count; ++j) {
                        weights[layer][static_cast<size_t>(i) * out_count + j] -= learning_rate * a * deltas[layer][j];
                    }
                }
                for (int j = 0; j < out_count; ++j) {
                    biases[layer][j] -= learning_rate * deltas[layer][j];
                }
            }
        }

        const float acc = 100.0f * static_cast<float>(correct) / static_cast<float>(samples.size());
        const float loss = loss_sum / static_cast<float>(samples.size());
        std::cout << "epoch " << (epoch + 1)
                  << "/" << epochs
                  << " loss=" << loss
                  << " train_acc=" << acc << "%\n";
    }
}

int NeuralNet::predict(const std::vector<float>& input, std::vector<float>* scores) const {
    const std::vector<std::vector<float> > activations = forward_activations(input);
    const std::vector<float>& y = activations.back();

    int pred = 0;
    for (int k = 1; k < OUTPUT; ++k) {
        if (y[k] > y[pred]) {
            pred = k;
        }
    }

    if (scores) {
        *scores = y;
    }
    return pred;
}

float NeuralNet::evaluate_accuracy(const std::vector<DigitSample>& samples, int limit) const {
    const int count = (limit > 0 && limit < static_cast<int>(samples.size())) ? limit : static_cast<int>(samples.size());
    if (count <= 0) {
        return 0.0f;
    }
    int correct = 0;
    for (int i = 0; i < count; ++i) {
        if (predict(samples[static_cast<size_t>(i)].pixels, nullptr) == samples[static_cast<size_t>(i)].label) {
            ++correct;
        }
    }
    return 100.0f * static_cast<float>(correct) / static_cast<float>(count);
}

void NeuralNet::save_binary(const std::string& path) const {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("cannot save model: " + path);
    }

    const char magic[4] = {'F', 'C', 'N', 'N'};
    const unsigned int layer_count = static_cast<unsigned int>(layer_sizes.size());
    out.write(magic, 4);
    out.write(reinterpret_cast<const char*>(&layer_count), sizeof(layer_count));
    for (size_t i = 0; i < layer_sizes.size(); ++i) {
        const int size = layer_sizes[i];
        out.write(reinterpret_cast<const char*>(&size), sizeof(size));
    }
    for (size_t layer = 0; layer < weights.size(); ++layer) {
        const unsigned int w_count = static_cast<unsigned int>(weights[layer].size());
        const unsigned int b_count = static_cast<unsigned int>(biases[layer].size());
        out.write(reinterpret_cast<const char*>(&w_count), sizeof(w_count));
        out.write(reinterpret_cast<const char*>(weights[layer].data()), static_cast<std::streamsize>(weights[layer].size() * sizeof(float)));
        out.write(reinterpret_cast<const char*>(&b_count), sizeof(b_count));
        out.write(reinterpret_cast<const char*>(biases[layer].data()), static_cast<std::streamsize>(biases[layer].size() * sizeof(float)));
    }
}

bool NeuralNet::load_binary(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return false;
    }

    char magic[4] = {};
    unsigned int layer_count = 0;
    in.read(magic, 4);
    in.read(reinterpret_cast<char*>(&layer_count), sizeof(layer_count));
    if (magic[0] != 'F' || magic[1] != 'C' || magic[2] != 'N' || magic[3] != 'N' ||
        layer_count != layer_sizes.size()) {
        return false;
    }

    std::vector<int> file_layers(layer_count, 0);
    for (unsigned int i = 0; i < layer_count; ++i) {
        in.read(reinterpret_cast<char*>(&file_layers[i]), sizeof(file_layers[i]));
    }
    if (file_layers != layer_sizes) {
        return false;
    }

    for (size_t layer = 0; layer < weights.size(); ++layer) {
        unsigned int w_count = 0;
        unsigned int b_count = 0;
        in.read(reinterpret_cast<char*>(&w_count), sizeof(w_count));
        if (w_count != weights[layer].size()) {
            return false;
        }
        in.read(reinterpret_cast<char*>(weights[layer].data()), static_cast<std::streamsize>(weights[layer].size() * sizeof(float)));
        in.read(reinterpret_cast<char*>(&b_count), sizeof(b_count));
        if (b_count != biases[layer].size()) {
            return false;
        }
        in.read(reinterpret_cast<char*>(biases[layer].data()), static_cast<std::streamsize>(biases[layer].size() * sizeof(float)));
    }

    return static_cast<bool>(in);
}

static void write_dat(const std::string& path, const std::vector<float>& values, int line_break) {
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("cannot write dat file: " + path);
    }
    out << std::setprecision(9);
    for (size_t i = 0; i < values.size(); ++i) {
        out << values[i];
        if (i + 1 != values.size()) {
            out << ",";
        }
        if (line_break > 0 && (static_cast<int>(i) + 1) % line_break == 0) {
            out << "\n";
        } else {
            out << " ";
        }
    }
}

void NeuralNet::export_dat_files(const std::string& dir) const {
    for (size_t layer = 0; layer < weights.size(); ++layer) {
        const std::string suffix = std::to_string(layer + 1);
        write_dat(dir + "\\weight" + suffix + ".dat", weights[layer], layer_sizes[layer + 1]);
        write_dat(dir + "\\bias" + suffix + ".dat", biases[layer], layer_sizes[layer + 1]);
    }
}
