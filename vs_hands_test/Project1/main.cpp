#include "digit_types.h"
#include "experiment_config.h"
#include "image_preprocess.h"
#include "mnist_loader.h"
#include "neural_net.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" unsigned char* stbi_load(char const* filename, int* x, int* y, int* comp, int req_comp);
extern "C" void stbi_image_free(void* retval_from_stbi_load);

static const char* MODEL_PATH = "out\\mnist_fcnn_model.bin";
static const char* MNIST_TEST_IMAGES = "data\\mnist\\t10k-images-idx3-ubyte";
static const char* MNIST_TEST_LABELS = "data\\mnist\\t10k-labels-idx1-ubyte";
static const char* EMNIST_TRAIN_IMAGES = "data\\emnist\\emnist-digits-train-images-idx3-ubyte";
static const char* EMNIST_TRAIN_LABELS = "data\\emnist\\emnist-digits-train-labels-idx1-ubyte";
static const char* EMNIST_TEST_IMAGES = "data\\emnist\\emnist-digits-test-images-idx3-ubyte";
static const char* EMNIST_TEST_LABELS = "data\\emnist\\emnist-digits-test-labels-idx1-ubyte";
static const char* RUNTIME_CONFIG_PATH = "out\\runtime_config.txt";
static int TRAIN_EPOCHS = 6;
static float TRAIN_LEARNING_RATE = 0.08f;
static const int MNIST_TRAIN_LIMIT = 0;
static const int EMNIST_TRAIN_LIMIT = 120000;
static const int MNIST_PER_LABEL_LIMIT = 6000;
static const int EMNIST_PER_LABEL_LIMIT = 12000;
static int MNIST_REPEAT = 2;
static int FONT_PER_LABEL_LIMIT = 200;
static size_t FONT_STYLE_LIMIT = 2000;
static int LOCAL_REPEAT = 4;
static int LOCAL_NINE_REPEAT = 2;
static int LOCAL_SEVEN_REPEAT = 1;
static bool USE_PRESET_TRAINING = false;
static bool OPEN_ANNOTATED_IMAGE = true;

enum class RunMode {
    Train,
    Test
};

static RunMode choose_run_mode() {
    std::cout << "Select run mode:\n";
    std::cout << "  1. Train model and export HLS weights\n";
    std::cout << "  2. Test existing model\n";
    std::cout << "Choice [1/2]: ";

    std::string choice;
    std::getline(std::cin, choice);
    if (choice == "1" || choice == "train" || choice == "Train") {
        return RunMode::Train;
    }
    if (choice == "2" || choice == "test" || choice == "Test" ||
        choice == "infer" || choice == "Infer") {
        return RunMode::Test;
    }
    throw std::runtime_error("invalid choice; enter 1 for train or 2 for test");
}

static RunMode parse_run_mode(int argc, char** argv) {
    if (argc < 2) {
        return choose_run_mode();
    }

    const std::string cmd = argv[1];
    if (cmd == "train") {
        return RunMode::Train;
    }
    if (cmd == "target3") {
        HIDDEN_LAYERS = {32, 16, 16};
        HIDDEN_ACTIVATION = ActivationType::Sigmoid;
        CAPTURE_REGION_SIZE = 112;
        TRAIN_EPOCHS = 6;
        TRAIN_LEARNING_RATE = 0.08f;
        USE_PRESET_TRAINING = true;
        return RunMode::Train;
    }
    if (cmd == "target4") {
        HIDDEN_LAYERS = {32, 16, 16, 16};
        HIDDEN_ACTIVATION = ActivationType::Sigmoid;
        CAPTURE_REGION_SIZE = 112;
        TRAIN_EPOCHS = 6;
        TRAIN_LEARNING_RATE = 0.08f;
        USE_PRESET_TRAINING = true;
        return RunMode::Train;
    }
    if (cmd == "target5") {
        HIDDEN_LAYERS = {32, 16, 16, 16, 16};
        HIDDEN_ACTIVATION = ActivationType::Sigmoid;
        CAPTURE_REGION_SIZE = 112;
        TRAIN_EPOCHS = 6;
        TRAIN_LEARNING_RATE = 0.08f;
        USE_PRESET_TRAINING = true;
        return RunMode::Train;
    }
    if (cmd == "bench") {
        if (argc < 4) {
            throw std::runtime_error("bench usage: Project1.exe bench <3|4|5> <sigmoid|tanh|relu> [epochs] [learning_rate] [mnist_repeat] [local_repeat] [nine_repeat] [seven_repeat]");
        }

        const int hidden_count = std::atoi(argv[2]);
        if (hidden_count == 3) {
            HIDDEN_LAYERS = {32, 16, 16};
        } else if (hidden_count == 4) {
            HIDDEN_LAYERS = {32, 16, 16, 16};
        } else if (hidden_count == 5) {
            HIDDEN_LAYERS = {32, 16, 16, 16, 16};
        } else {
            throw std::runtime_error("bench hidden layer count must be 3, 4, or 5");
        }

        const std::string activation = argv[3];
        if (activation == "sigmoid" || activation == "Sigmoid") {
            HIDDEN_ACTIVATION = ActivationType::Sigmoid;
        } else if (activation == "tanh" || activation == "Tanh") {
            HIDDEN_ACTIVATION = ActivationType::Tanh;
        } else if (activation == "relu" || activation == "ReLU") {
            HIDDEN_ACTIVATION = ActivationType::Relu;
        } else {
            throw std::runtime_error("bench activation must be sigmoid, tanh, or relu");
        }

        if (argc >= 5) {
            TRAIN_EPOCHS = std::atoi(argv[4]);
        }
        if (argc >= 6) {
            TRAIN_LEARNING_RATE = static_cast<float>(std::atof(argv[5]));
        }
        if (argc >= 7) {
            MNIST_REPEAT = std::atoi(argv[6]);
        }
        if (argc >= 8) {
            LOCAL_REPEAT = std::atoi(argv[7]);
        }
        if (argc >= 9) {
            LOCAL_NINE_REPEAT = std::atoi(argv[8]);
        }
        if (argc >= 10) {
            LOCAL_SEVEN_REPEAT = std::atoi(argv[9]);
        }
        if (TRAIN_EPOCHS <= 0 || TRAIN_LEARNING_RATE <= 0.0f) {
            throw std::runtime_error("bench epochs and learning_rate must be positive");
        }
        CAPTURE_REGION_SIZE = 112;
        USE_PRESET_TRAINING = true;
        OPEN_ANNOTATED_IMAGE = false;
        return RunMode::Train;
    }
    if (cmd == "test" || cmd == "infer") {
        return RunMode::Test;
    }
    if (cmd == "help" || cmd == "--help" || cmd == "-h") {
        std::cout << "Usage:\n";
        std::cout << "  Project1.exe          choose train or test interactively\n";
        std::cout << "  Project1.exe train    retrain model and export HLS weights\n";
        std::cout << "  Project1.exe target3  train preset {32,16,16} for test.jpg and >=95% test accuracy\n";
        std::cout << "  Project1.exe target4  train preset {32,16,16,16} for comparison\n";
        std::cout << "  Project1.exe target5  train preset {32,16,16,16,16} for comparison\n";
        std::cout << "  Project1.exe bench <3|4|5> <sigmoid|tanh|relu> [epochs] [learning_rate] [mnist_repeat] [local_repeat] [nine_repeat] [seven_repeat]\n";
        std::cout << "  Project1.exe test     load model, print test accuracy, recognize images\n";
        std::cout << "  Project1.exe infer    alias of test\n";
        std::exit(EXIT_SUCCESS);
    }

    throw std::runtime_error("unknown command; use train, test, infer, or help");
}

static std::string read_choice(const std::string& prompt) {
    std::cout << prompt;
    std::string choice;
    std::getline(std::cin, choice);
    return choice;
}

static const char* activation_display_name(ActivationType activation) {
    switch (activation) {
    case ActivationType::Relu:
        return "ReLU";
    case ActivationType::Tanh:
        return "Tanh";
    case ActivationType::Sigmoid:
    default:
        return "Sigmoid";
    }
}

static const char* box_color_display_name(BoxColor color) {
    switch (color) {
    case BoxColor::Blue:
        return "Blue";
    case BoxColor::Green:
        return "Green";
    case BoxColor::Black:
    default:
        return "Black";
    }
}

static std::string hidden_layers_to_string() {
    std::ostringstream oss;
    oss << "{";
    for (size_t i = 0; i < HIDDEN_LAYERS.size(); ++i) {
        if (i > 0) {
            oss << ", ";
        }
        oss << HIDDEN_LAYERS[i];
    }
    oss << "}";
    return oss.str();
}

static std::vector<int> parse_hidden_layer_sizes(const std::string& text, size_t expected_count) {
    std::string normalized = text;
    for (size_t i = 0; i < normalized.size(); ++i) {
        if (normalized[i] == ',') {
            normalized[i] = ' ';
        }
    }

    std::istringstream iss(normalized);
    std::vector<int> sizes;
    int value = 0;
    while (iss >> value) {
        if (value <= 0 || value > 256) {
            throw std::runtime_error("hidden layer node count must be between 1 and 256");
        }
        sizes.push_back(value);
    }

    if (sizes.size() != expected_count) {
        std::ostringstream oss;
        oss << "expected " << expected_count << " hidden layer node counts";
        throw std::runtime_error(oss.str());
    }
    return sizes;
}

static void choose_training_options() {
    {
        std::cout << "\n(1) Hidden layer count:\n";
        std::cout << "  1. 3 layers  {32, 16, 16}\n";
        std::cout << "  2. 4 layers  {32, 16, 16, 16}\n";
        std::cout << "  3. 5 layers  {32, 16, 16, 16, 16}\n";
        const std::string choice = read_choice("Choice [1/2/3, Enter=1]: ");
        if (choice.empty() || choice == "1" || choice == "3layers") {
            HIDDEN_LAYERS = {32, 16, 16};
        } else if (choice == "2" || choice == "4layers") {
            HIDDEN_LAYERS = {32, 16, 16, 16};
        } else if (choice == "3" || choice == "5layers") {
            HIDDEN_LAYERS = {32, 16, 16, 16, 16};
        } else {
            throw std::runtime_error("invalid hidden layer choice");
        }

        std::cout << "\nHidden layer node counts:\n";
        std::cout << "  Current default: " << hidden_layers_to_string() << "\n";
        std::cout << "  Example: ";
        if (HIDDEN_LAYERS.size() == 3) {
            std::cout << "64 32 16\n";
        } else if (HIDDEN_LAYERS.size() == 4) {
            std::cout << "32 16 16 16\n";
        } else {
            std::cout << "32 16 16 16 16\n";
        }
        const std::string nodes = read_choice("Node counts [Enter to keep default]: ");
        if (!nodes.empty()) {
            HIDDEN_LAYERS = parse_hidden_layer_sizes(nodes, HIDDEN_LAYERS.size());
        }
    }

    {
        std::cout << "\n(2) Hidden activation:\n";
        std::cout << "  1. ReLU\n";
        std::cout << "  2. Tanh\n";
        std::cout << "  3. Sigmoid\n";
        const std::string choice = read_choice("Choice [1/2/3]: ");
        if (choice == "1" || choice == "relu" || choice == "ReLU") {
            HIDDEN_ACTIVATION = ActivationType::Relu;
        } else if (choice == "2" || choice == "tanh" || choice == "Tanh") {
            HIDDEN_ACTIVATION = ActivationType::Tanh;
        } else if (choice == "3" || choice == "sigmoid" || choice == "Sigmoid") {
            HIDDEN_ACTIVATION = ActivationType::Sigmoid;
        } else {
            throw std::runtime_error("invalid activation choice");
        }
    }

    {
        std::cout << "\n(3) Camera capture digit region:\n";
        std::cout << "  1. 112x112\n";
        std::cout << "  2. 140x140\n";
        const std::string choice = read_choice("Choice [1/2]: ");
        if (choice == "1" || choice == "112") {
            CAPTURE_REGION_SIZE = 112;
        } else if (choice == "2" || choice == "140") {
            CAPTURE_REGION_SIZE = 140;
        } else {
            throw std::runtime_error("invalid capture region choice");
        }
    }

    {
        const std::string choice = read_choice("\nTraining epochs [default 6]: ");
        if (!choice.empty()) {
            const int epochs = std::atoi(choice.c_str());
            if (epochs <= 0) {
                throw std::runtime_error("training epochs must be a positive integer");
            }
            TRAIN_EPOCHS = epochs;
        }
    }

    std::cout << "\nselected training config: hidden_layers=" << hidden_layers_to_string()
              << ", activation=" << activation_display_name(HIDDEN_ACTIVATION)
              << ", capture=" << CAPTURE_REGION_SIZE << "x" << CAPTURE_REGION_SIZE
              << ", epochs=" << TRAIN_EPOCHS
              << ", learning_rate=" << TRAIN_LEARNING_RATE << "\n";
}

static void choose_test_options() {
    std::cout << "\n(4) Digit box color:\n";
    std::cout << "  1. Blue\n";
    std::cout << "  2. Green\n";
    std::cout << "  3. Black\n";
    const std::string choice = read_choice("Choice [1/2/3]: ");
    if (choice == "1" || choice == "blue" || choice == "Blue") {
        BOX_COLOR = BoxColor::Blue;
    } else if (choice == "2" || choice == "green" || choice == "Green") {
        BOX_COLOR = BoxColor::Green;
    } else if (choice == "3" || choice == "black" || choice == "Black") {
        BOX_COLOR = BoxColor::Black;
    } else {
        throw std::runtime_error("invalid box color choice");
    }
    std::cout << "selected box color: " << box_color_display_name(BOX_COLOR) << "\n";
}

static void save_runtime_config() {
    std::ofstream out(RUNTIME_CONFIG_PATH);
    if (!out) {
        throw std::runtime_error("cannot write runtime config: " + std::string(RUNTIME_CONFIG_PATH));
    }

    out << "hidden_layers";
    for (size_t i = 0; i < HIDDEN_LAYERS.size(); ++i) {
        out << " " << HIDDEN_LAYERS[i];
    }
    out << "\n";
    out << "activation " << activation_display_name(HIDDEN_ACTIVATION) << "\n";
    out << "capture " << CAPTURE_REGION_SIZE << "\n";
    out << "epochs " << TRAIN_EPOCHS << "\n";
    out << "learning_rate " << TRAIN_LEARNING_RATE << "\n";
}

static bool load_runtime_config() {
    std::ifstream in(RUNTIME_CONFIG_PATH);
    if (!in) {
        return false;
    }

    std::string key;
    while (in >> key) {
        if (key == "hidden_layers") {
            std::string line;
            std::getline(in, line);
            std::istringstream iss(line);
            std::vector<int> sizes;
            int value = 0;
            while (iss >> value) {
                if (value > 0 && value <= 256) {
                    sizes.push_back(value);
                }
            }
            if (!sizes.empty()) {
                HIDDEN_LAYERS = sizes;
            }
        } else if (key == "hidden_count") {
            int count = 0;
            in >> count;
            if (count == 3) {
                HIDDEN_LAYERS = {32, 16, 16};
            } else if (count == 4) {
                HIDDEN_LAYERS = {32, 16, 16, 16};
            } else if (count == 5) {
                HIDDEN_LAYERS = {32, 16, 16, 16, 16};
            }
        } else if (key == "activation") {
            std::string value;
            in >> value;
            if (value == "ReLU") {
                HIDDEN_ACTIVATION = ActivationType::Relu;
            } else if (value == "Tanh") {
                HIDDEN_ACTIVATION = ActivationType::Tanh;
            } else if (value == "Sigmoid") {
                HIDDEN_ACTIVATION = ActivationType::Sigmoid;
            }
        } else if (key == "capture") {
            in >> CAPTURE_REGION_SIZE;
        } else if (key == "epochs") {
            in >> TRAIN_EPOCHS;
        } else if (key == "learning_rate") {
            in >> TRAIN_LEARNING_RATE;
        }
    }
    return true;
}

static void print_mnist_test_accuracy(const NeuralNet& net) {
    std::cout << "\nloading MNIST test dataset...\n";
    const std::vector<DigitSample> test = load_mnist_dataset(
        MNIST_TEST_IMAGES,
        MNIST_TEST_LABELS,
        0);
    std::cout << "MNIST test samples : " << test.size() << "\n";
    std::cout << "MNIST test accuracy: "
              << std::fixed << std::setprecision(2)
              << net.evaluate_accuracy(test, 10000) << "%\n";
}

static bool file_exists(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return static_cast<bool>(in);
}

static void print_emnist_test_accuracy_if_available(const NeuralNet& net) {
    if (!file_exists(EMNIST_TEST_IMAGES) || !file_exists(EMNIST_TEST_LABELS)) {
        std::cout << "EMNIST Digits test dataset: not found, skipped\n";
        return;
    }

    std::cout << "\nloading EMNIST Digits test dataset...\n";
    const std::vector<DigitSample> test = load_emnist_dataset(
        EMNIST_TEST_IMAGES,
        EMNIST_TEST_LABELS,
        0);
    std::cout << "EMNIST Digits test samples : " << test.size() << "\n";
    std::cout << "EMNIST Digits test accuracy: "
              << std::fixed << std::setprecision(2)
              << net.evaluate_accuracy(test, 40000) << "%\n";
}

static std::vector<DigitSample> filter_label_samples(const std::vector<DigitSample>& samples, int label) {
    std::vector<DigitSample> filtered;
    for (size_t i = 0; i < samples.size(); ++i) {
        if (samples[i].label == label) {
            filtered.push_back(samples[i]);
        }
    }
    return filtered;
}

static void append_repeated_samples(std::vector<DigitSample>& dst,
                                    const std::vector<DigitSample>& src,
                                    int repeat) {
    for (int i = 0; i < repeat; ++i) {
        dst.insert(dst.end(), src.begin(), src.end());
    }
}

static void cap_samples_per_label(std::vector<DigitSample>& samples, int max_per_label) {
    if (max_per_label <= 0) {
        return;
    }

    int counts[10] = {};
    std::vector<DigitSample> capped;
    capped.reserve(samples.size());
    for (size_t i = 0; i < samples.size(); ++i) {
        const int label = samples[i].label;
        if (label >= 0 && label < 10 && counts[label] < max_per_label) {
            capped.push_back(samples[i]);
            ++counts[label];
        }
    }
    samples.swap(capped);
}

static void train_model(NeuralNet& net, int epochs) {
    std::cout << "network architecture: " << net.architecture_name() << "\n";
    std::cout << "capture region size: " << CAPTURE_REGION_SIZE << "x" << CAPTURE_REGION_SIZE << "\n";
    std::cout << "loading MNIST train dataset...\n";
    std::vector<DigitSample> train = load_mnist_dataset(
        "data\\mnist\\train-images-idx3-ubyte",
        "data\\mnist\\train-labels-idx1-ubyte",
        MNIST_TRAIN_LIMIT);
    cap_samples_per_label(train, MNIST_PER_LABEL_LIMIT);
    const std::vector<DigitSample> mnist_train = train;

    std::cout << "MNIST train samples: " << train.size() << "\n";

    if (file_exists(EMNIST_TRAIN_IMAGES) && file_exists(EMNIST_TRAIN_LABELS)) {
        std::vector<DigitSample> emnist_digits = load_emnist_dataset(
            EMNIST_TRAIN_IMAGES,
            EMNIST_TRAIN_LABELS,
            EMNIST_TRAIN_LIMIT);
        cap_samples_per_label(emnist_digits, EMNIST_PER_LABEL_LIMIT);
        std::cout << "EMNIST Digits train samples added: " << emnist_digits.size() << "\n";
        train.insert(train.end(), emnist_digits.begin(), emnist_digits.end());
    } else {
        std::cout << "EMNIST Digits train dataset not found; run tools\\download_emnist_digits.py to add it\n";
    }

    std::vector<DigitSample> local = load_local_labeled_samples();
    std::vector<DigitSample> local_folder = load_labeled_digit_folders("data\\local_digits");
    local.insert(local.end(), local_folder.begin(), local_folder.end());
    std::vector<DigitSample> local_aug = augment_samples(local);
    std::vector<DigitSample> local_style_aug = augment_handwriting_styles(local);
    std::vector<DigitSample> local_nines = filter_label_samples(local, 9);
    std::vector<DigitSample> local_sevens = filter_label_samples(local, 7);
    std::vector<DigitSample> local_nine_aug = augment_handwriting_styles(local_nines);
    std::vector<DigitSample> local_seven_aug = augment_handwriting_styles(local_sevens);
    std::vector<DigitSample> font_digits = load_font_digit_samples("data\\font_digits\\font_digits.bin");
    cap_samples_per_label(font_digits, FONT_PER_LABEL_LIMIT);
    std::vector<DigitSample> font_style_aug = augment_handwriting_styles(font_digits);
    if (font_style_aug.size() > FONT_STYLE_LIMIT) {
        font_style_aug.resize(FONT_STYLE_LIMIT);
    }
    std::cout << "local paper/folder samples: " << local.size()
              << " (folder samples: " << local_folder.size() << ")"
              << ", shifted: " << local_aug.size()
              << ", handwriting style: " << local_style_aug.size() << "\n";
    std::cout << "font digit samples : " << font_digits.size()
              << ", handwriting style: " << font_style_aug.size() << "\n";
    std::cout << "local 9 samples for reinforcement: " << local_nines.size()
              << ", augmented: " << local_nine_aug.size() << "\n";
    std::cout << "local 7 samples for contrast: " << local_sevens.size()
              << ", augmented: " << local_seven_aug.size() << "\n";

    train.insert(train.end(), local_aug.begin(), local_aug.end());
    train.insert(train.end(), local_style_aug.begin(), local_style_aug.end());
    train.insert(train.end(), font_digits.begin(), font_digits.end());
    train.insert(train.end(), font_style_aug.begin(), font_style_aug.end());
    train.insert(train.end(), local_nine_aug.begin(), local_nine_aug.end());
    train.insert(train.end(), local_seven_aug.begin(), local_seven_aug.end());
    append_repeated_samples(train, mnist_train, MNIST_REPEAT);
    // Keep local paper samples important without letting them dominate training time.
    for (int repeat = 0; repeat < LOCAL_REPEAT; ++repeat) {
        train.insert(train.end(), local_aug.begin(), local_aug.end());
        train.insert(train.end(), local_style_aug.begin(), local_style_aug.end());
    }
    append_repeated_samples(train, local_nine_aug, LOCAL_NINE_REPEAT);
    append_repeated_samples(train, local_seven_aug, LOCAL_SEVEN_REPEAT);

    std::cout << "final optimized train samples: " << train.size() << "\n";
    std::cout << "sample optimization: MNIST limit=" << MNIST_TRAIN_LIMIT
              << ", EMNIST limit=" << EMNIST_TRAIN_LIMIT
              << ", MNIST per label=" << MNIST_PER_LABEL_LIMIT
              << ", EMNIST per label=" << EMNIST_PER_LABEL_LIMIT
              << ", MNIST repeat=" << MNIST_REPEAT
              << ", font per label=" << FONT_PER_LABEL_LIMIT
              << ", local repeat=" << LOCAL_REPEAT << "\n";

    net.randomize(20260603);
    net.train(train, epochs, TRAIN_LEARNING_RATE);

    std::cout << "local sample accuracy: "
              << std::fixed << std::setprecision(2)
              << net.evaluate_accuracy(local, 0) << "%\n";

    net.save_binary(MODEL_PATH);
    net.export_dat_files("out");
    save_runtime_config();
    std::cout << "model saved: " << MODEL_PATH << "\n";
    std::cout << "dat files exported to: out\\weight*.dat and out\\bias*.dat\n";
    std::cout << "runtime config saved: " << RUNTIME_CONFIG_PATH << "\n";
}

static void print_scores(const std::vector<float>& scores) {
    std::cout << " scores=[";
    for (size_t i = 0; i < scores.size(); ++i) {
        std::cout << i << ":" << std::fixed << std::setprecision(2) << scores[i];
        if (i + 1 != scores.size()) {
            std::cout << " ";
        }
    }
    std::cout << "]";
}

static void set_rgb(std::vector<unsigned char>& rgb, int width, int height,
                    int x, int y, unsigned char r, unsigned char g, unsigned char b) {
    if (x < 0 || y < 0 || x >= width || y >= height) {
        return;
    }
    const size_t idx = (static_cast<size_t>(y) * width + x) * 3;
    rgb[idx + 0] = r;
    rgb[idx + 1] = g;
    rgb[idx + 2] = b;
}

static void draw_rect(std::vector<unsigned char>& rgb, int width, int height,
                      int x1, int y1, int x2, int y2,
                      unsigned char r, unsigned char g, unsigned char b) {
    x1 = std::max(0, std::min(width, x1));
    y1 = std::max(0, std::min(height, y1));
    x2 = std::max(0, std::min(width, x2));
    y2 = std::max(0, std::min(height, y2));

    for (int t = 0; t < 4; ++t) {
        for (int x = x1; x < x2; ++x) {
            set_rgb(rgb, width, height, x, y1 + t, r, g, b);
            set_rgb(rgb, width, height, x, y2 - 1 - t, r, g, b);
        }
        for (int y = y1; y < y2; ++y) {
            set_rgb(rgb, width, height, x1 + t, y, r, g, b);
            set_rgb(rgb, width, height, x2 - 1 - t, y, r, g, b);
        }
    }
}

static bool seven_segment_on(int digit, int segment) {
    static const unsigned char bits[10] = {
        0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f
    };
    return (bits[digit] & (1 << segment)) != 0;
}

static void draw_segment_digit(std::vector<unsigned char>& rgb, int width, int height,
                               int x, int y, int digit) {
    const int thick = 3;
    const int w = 16;
    const int h = 28;

    const int segs[7][4] = {
        {2, 0, w - 2, thick},
        {w - thick, 2, w, h / 2},
        {w - thick, h / 2, w, h - 2},
        {2, h - thick, w - 2, h},
        {0, h / 2, thick, h - 2},
        {0, 2, thick, h / 2},
        {2, h / 2 - thick / 2, w - 2, h / 2 + thick / 2 + 1},
    };

    for (int s = 0; s < 7; ++s) {
        if (!seven_segment_on(digit, s)) {
            continue;
        }
        for (int yy = segs[s][1]; yy < segs[s][3]; ++yy) {
            for (int xx = segs[s][0]; xx < segs[s][2]; ++xx) {
                set_rgb(rgb, width, height, x + xx, y + yy, 255, 0, 0);
            }
        }
    }
}

static void save_bmp24(const std::string& path, const std::vector<unsigned char>& rgb,
                       int width, int height) {
    const int row_stride = ((width * 3 + 3) / 4) * 4;
    const unsigned int pixel_bytes = static_cast<unsigned int>(row_stride * height);
    const unsigned int file_size = 54 + pixel_bytes;

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("cannot save image: " + path);
    }

    unsigned char header[54] = {};
    header[0] = 'B';
    header[1] = 'M';
    header[2] = static_cast<unsigned char>(file_size);
    header[3] = static_cast<unsigned char>(file_size >> 8);
    header[4] = static_cast<unsigned char>(file_size >> 16);
    header[5] = static_cast<unsigned char>(file_size >> 24);
    header[10] = 54;
    header[14] = 40;
    header[18] = static_cast<unsigned char>(width);
    header[19] = static_cast<unsigned char>(width >> 8);
    header[20] = static_cast<unsigned char>(width >> 16);
    header[21] = static_cast<unsigned char>(width >> 24);
    header[22] = static_cast<unsigned char>(height);
    header[23] = static_cast<unsigned char>(height >> 8);
    header[24] = static_cast<unsigned char>(height >> 16);
    header[25] = static_cast<unsigned char>(height >> 24);
    header[26] = 1;
    header[28] = 24;
    header[34] = static_cast<unsigned char>(pixel_bytes);
    header[35] = static_cast<unsigned char>(pixel_bytes >> 8);
    header[36] = static_cast<unsigned char>(pixel_bytes >> 16);
    header[37] = static_cast<unsigned char>(pixel_bytes >> 24);
    out.write(reinterpret_cast<const char*>(header), sizeof(header));

    std::vector<unsigned char> row(static_cast<size_t>(row_stride), 0);
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const size_t src = (static_cast<size_t>(y) * width + x) * 3;
            const size_t dst = static_cast<size_t>(x) * 3;
            row[dst + 0] = rgb[src + 2];
            row[dst + 1] = rgb[src + 1];
            row[dst + 2] = rgb[src + 0];
        }
        out.write(reinterpret_cast<const char*>(row.data()), row.size());
    }
}

static void recognize_and_box_image(NeuralNet& net, const std::string& path,
                                    const std::string& output_path, int min_pixels) {
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 3);
    if (!data) {
        throw std::runtime_error("cannot load image: " + path);
    }

    std::vector<unsigned char> rgb(data, data + static_cast<size_t>(width) * height * 3);
    stbi_image_free(data);

    const GrayImage img = load_gray_image(path);
    const int threshold = choose_threshold(img);
    const std::vector<ImageComponent> comps = find_digit_components(img, threshold, min_pixels);

    std::cout << "\nannotated image: " << path << "\n";
    std::cout << "saving boxed result: " << output_path << "\n";

    for (size_t i = 0; i < comps.size(); ++i) {
        const std::vector<float> x = component_to_28x28(img, comps[i], threshold);
        const int label = net.predict(x, nullptr);

        const int bw = comps[i].x2 - comps[i].x1;
        const int bh = comps[i].y2 - comps[i].y1;
        int mx = bw / 4;
        int top_margin = bh / 4;
        int bottom_margin = bh / 10;
        mx = std::max(18, std::min(70, mx));
        top_margin = std::max(28, std::min(90, top_margin));
        bottom_margin = std::max(12, std::min(35, bottom_margin));

        const int x1 = comps[i].x1 - mx;
        const int y1 = comps[i].y1 - top_margin;
        const int x2 = comps[i].x2 + mx;
        const int y2 = comps[i].y2 + bottom_margin;
        unsigned char box_r = 0;
        unsigned char box_g = 255;
        unsigned char box_b = 0;
        if (BOX_COLOR == BoxColor::Blue) {
            box_r = 0;
            box_g = 0;
            box_b = 255;
        } else if (BOX_COLOR == BoxColor::Black) {
            box_r = 0;
            box_g = 0;
            box_b = 0;
        }
        draw_rect(rgb, width, height, x1, y1, x2, y2, box_r, box_g, box_b);

        int ly = y1 + 8;
        if (ly + 28 > y2) {
            ly = std::max(0, y1 - 32);
        }
        draw_segment_digit(rgb, width, height, x1 + 8, ly, label);
    }

    save_bmp24(output_path, rgb, width, height);
    if (OPEN_ANNOTATED_IMAGE) {
        system(("start \"\" \"" + output_path + "\"").c_str());
    }
}

static void recognize_image(NeuralNet& net, const std::string& path, int min_pixels) {
    const GrayImage img = load_gray_image(path);
    const int threshold = choose_threshold(img);
    const std::vector<ImageComponent> comps = find_digit_components(img, threshold, min_pixels);

    std::cout << "\nimage: " << path << "\n";
    std::cout << "size: " << img.width << "x" << img.height
              << ", threshold: " << threshold
              << ", digit count: " << comps.size() << "\n";

    std::cout << "recognized: ";
    std::vector<int> labels;
    for (size_t i = 0; i < comps.size(); ++i) {
        const std::vector<float> x = component_to_28x28(img, comps[i], threshold);
        const int label = net.predict(x, nullptr);
        labels.push_back(label);
        std::cout << label << " ";
    }
    std::cout << "\n";

    for (size_t i = 0; i < comps.size(); ++i) {
        const std::vector<float> x = component_to_28x28(img, comps[i], threshold);
        std::vector<float> scores;
        const int label = net.predict(x, &scores);
        std::cout << "#" << i
                  << " bbox=(" << comps[i].x1 << "," << comps[i].y1 << ")-("
                  << comps[i].x2 << "," << comps[i].y2 << ")"
                  << " pixels=" << comps[i].pixels
                  << " label=" << label;
        print_scores(scores);
        std::cout << "\n";
    }
}

int main(int argc, char** argv) {
    try {
        const RunMode mode = parse_run_mode(argc, argv);

        if (mode == RunMode::Train) {
            if (!USE_PRESET_TRAINING) {
                choose_training_options();
            } else {
                std::cout << "preset training config: hidden_layers=" << hidden_layers_to_string()
                          << ", activation=" << activation_display_name(HIDDEN_ACTIVATION)
                          << ", capture=" << CAPTURE_REGION_SIZE << "x" << CAPTURE_REGION_SIZE
                          << ", epochs=" << TRAIN_EPOCHS
                          << ", learning_rate=" << TRAIN_LEARNING_RATE << "\n";
            }
        } else {
            if (load_runtime_config()) {
                std::cout << "loaded runtime config: " << RUNTIME_CONFIG_PATH << "\n";
                std::cout << "model config: hidden_layers=" << hidden_layers_to_string()
                          << ", activation=" << activation_display_name(HIDDEN_ACTIVATION)
                          << ", capture=" << CAPTURE_REGION_SIZE << "x" << CAPTURE_REGION_SIZE << "\n";
            } else {
                std::cout << "runtime config not found, using default model config\n";
            }
            choose_test_options();
        }

        NeuralNet net;

        if (mode == RunMode::Train) {
            train_model(net, TRAIN_EPOCHS);
        } else {
            if (!net.load_binary(MODEL_PATH)) {
                throw std::runtime_error("model not found; run Project1.exe train first");
            }
            std::cout << "loaded existing model: " << MODEL_PATH << "\n";
        }

        print_mnist_test_accuracy(net);
        print_emnist_test_accuracy_if_available(net);
        recognize_image(net, "..\\..\\digit.png", 50);
        recognize_image(net, "..\\..\\test.jpg", 150);
        recognize_and_box_image(net, "..\\..\\test.jpg", "out\\vs_test_result.bmp", 150);
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
