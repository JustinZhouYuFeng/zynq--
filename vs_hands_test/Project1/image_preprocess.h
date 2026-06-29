#ifndef IMAGE_PREPROCESS_H
#define IMAGE_PREPROCESS_H

#include "digit_types.h"
#include "experiment_config.h"

#include <string>
#include <vector>

GrayImage load_gray_image(const std::string& path);
int choose_threshold(const GrayImage& img);
std::vector<ImageComponent> find_digit_components(const GrayImage& img, int threshold, int min_pixels);
std::vector<float> component_to_28x28(const GrayImage& img, const ImageComponent& comp, int threshold);
std::vector<float> centered_region_to_28x28(const GrayImage& img, const ImageComponent& comp, int threshold);
std::vector<DigitSample> load_local_labeled_samples();
std::vector<DigitSample> load_labeled_digit_folders(const std::string& root);
std::vector<DigitSample> load_font_digit_samples(const std::string& path);
std::vector<DigitSample> augment_samples(const std::vector<DigitSample>& base);
std::vector<DigitSample> augment_handwriting_styles(const std::vector<DigitSample>& base);

#endif
