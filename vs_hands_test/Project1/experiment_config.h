#ifndef EXPERIMENT_CONFIG_H
#define EXPERIMENT_CONFIG_H

#include <vector>

enum class ActivationType {
    Relu,
    Tanh,
    Sigmoid
};

// Runtime experiment options. main.cpp updates these before constructing NeuralNet.
inline std::vector<int> HIDDEN_LAYERS = {32, 16, 16};

inline ActivationType HIDDEN_ACTIVATION = ActivationType::Sigmoid;

inline int CAPTURE_REGION_SIZE = 112;

enum class BoxColor {
    Blue,
    Green,
    Black
};

inline BoxColor BOX_COLOR = BoxColor::Green;

#endif
