# Zynq Vision Digits

A Zynq/FPGA handwritten digit recognition project that moves from desktop C++
validation to Vitis HLS implementation and Vivado integration.

The project contains:

- A C++ recognition prototype for local validation.
- Vitis HLS source for handwritten digit recognition.
- Test images and handwritten digit references.
- Vivado/Vitis helper Tcl scripts and selected implementation reports.
- A Chinese experiment report for project documentation.

## Repository Layout

```text
src/                         Minimal CMake C++ prototype
vs_hands_test/Project1/       Visual Studio validation project
hls/hls_mnist_recognition/    Vitis HLS source, scripts, and test bench
third_party/                  Header-only dependencies
report_figures/               Figures used by the experiment report
```

Generated Vivado/HLS work directories, large datasets, build outputs, and
temporary logs are intentionally excluded from Git.

## Build the CMake Prototype

1. Open Visual Studio.
2. Select `Open a local folder`.
3. Open this repository folder.
4. Choose the `hls_digit_recognition` CMake target and run it.

The program defaults to recognizing both `digit.png` and `test.jpg`.

## Visual Studio Validation Project

The fuller PC-side validation project is under `vs_hands_test/Project1`.
Open `Project1.slnx` in Visual Studio and build the project. The raw MNIST
dataset and generated output snapshots are not committed; regenerate or place
local datasets under `vs_hands_test/Project1/data/` when needed.

## HLS Flow

The Vitis HLS project source is under `hls/hls_mnist_recognition/src`.
Useful scripts are kept beside it, including:

- `run_csim_2017.tcl`
- `run_csynth_2017.tcl`
- `run_export_2017.tcl`
- `run_video_csim_2017.tcl`
- `run_video_export_2017.tcl`

Generated HLS solutions are ignored so the repository stays small and
reproducible.

## Algorithm

- Convert image to grayscale.
- Threshold the image into foreground/background pixels.
- Find connected components.
- Extract simple digit features on a 28x28 normalized grid.
- Classify each component and print the recognized labels.

The image-reading code uses `third_party/stb_image.h` for PC simulation only. The recognition flow itself is array-based and is intended to be moved into HLS after the Visual Studio result is stable.

## License

This project is released under the MIT License. See `LICENSE`.
