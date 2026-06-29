cd ..
open_project hls_mnist_recognition_clean
set_top net_top
add_files hls_mnist_recognition/src/bias1.dat
add_files hls_mnist_recognition/src/bias2.dat
add_files hls_mnist_recognition/src/bias3.dat
add_files hls_mnist_recognition/src/bias4.dat
add_files hls_mnist_recognition/src/handwriting.cpp
add_files hls_mnist_recognition/src/handwriting.h
add_files hls_mnist_recognition/src/text.h
add_files hls_mnist_recognition/src/weight1.dat
add_files hls_mnist_recognition/src/weight2.dat
add_files hls_mnist_recognition/src/weight3.dat
add_files hls_mnist_recognition/src/weight4.dat
open_solution "solution1"
set_part {xc7z020clg400-1} -tool vivado
create_clock -period 20 -name default
csynth_design
