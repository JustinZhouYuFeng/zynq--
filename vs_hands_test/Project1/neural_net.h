#ifndef NEURAL_NET_H
#define NEURAL_NET_H

#include "digit_types.h"
#include "experiment_config.h"

#include <string>
#include <vector>

class NeuralNet {
public:
    NeuralNet();

    void randomize(unsigned int seed);
    void train(std::vector<DigitSample>& samples, int epochs, float learning_rate);
    int predict(const std::vector<float>& input, std::vector<float>* scores = nullptr) const;
    float evaluate_accuracy(const std::vector<DigitSample>& samples, int limit) const;

    void save_binary(const std::string& path) const;
    bool load_binary(const std::string& path);
    void export_dat_files(const std::string& dir) const;
    std::string architecture_name() const;

private:
    static const int INPUT = 784;
    static const int OUTPUT = 10;

    // Hidden layers are configured in experiment_config.h.
    // Examples:
    //   {16, 16}      means 784 -> 16 -> 16 -> 10
    //   {16, 16, 16}  means 784 -> 16 -> 16 -> 16 -> 10
    //   {32, 16, 16}  means 784 -> 32 -> 16 -> 16 -> 10

    std::vector<int> layer_sizes;
    std::vector<std::vector<float> > weights;
    std::vector<std::vector<float> > biases;

    std::vector<std::vector<float> > forward_activations(const std::vector<float>& input) const;
};

#endif
