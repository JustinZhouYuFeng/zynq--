#ifndef MNIST_LOADER_H
#define MNIST_LOADER_H

#include "digit_types.h"

#include <string>
#include <vector>

std::vector<DigitSample> load_mnist_dataset(const std::string& images_path, const std::string& labels_path, int limit);
std::vector<DigitSample> load_emnist_dataset(const std::string& images_path, const std::string& labels_path, int limit);

#endif
