open_project hls_mnist_recognition_video_csim
set_top video_top
add_files src/handwriting.cpp
add_files -tb test_bench/video_test.cpp
add_files -tb 0.png
add_files -tb 1.png
add_files -tb 2.png
add_files -tb 3.png
add_files -tb 4.png
add_files -tb 5.png
add_files -tb 6.png
add_files -tb 7.png
add_files -tb 8.png
add_files -tb 9.png
open_solution solution1
set_part {xc7z020clg400-1}
create_clock -period 10 -name default
csim_design
exit
