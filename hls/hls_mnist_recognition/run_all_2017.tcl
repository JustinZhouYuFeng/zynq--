open_project hls_mnist_recognition
set_top net_top
for {set i 1} {$i <= 6} {incr i} {
    if {[file exists src/bias$i.dat]} { add_files src/bias$i.dat }
}
add_files src/handwriting.cpp
add_files src/handwriting.h
add_files src/text.h
for {set i 1} {$i <= 6} {incr i} {
    if {[file exists src/weight$i.dat]} { add_files src/weight$i.dat }
}
add_files -tb test_bench/test.jpg
add_files -tb test_bench/test.cpp
open_solution "solution1"
set_part {xc7z020clg400-1} -tool vivado
create_clock -period 20 -name default
csim_design -clean
csynth_design
cosim_design
export_design -format ip_catalog
