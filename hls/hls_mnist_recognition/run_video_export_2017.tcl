open_project hls_mnist_recognition_video
set_top video_top
for {set i 1} {$i <= 6} {incr i} {
    if {[file exists src/bias$i.dat]} { add_files src/bias$i.dat }
}
add_files src/handwriting.cpp
add_files src/handwriting.h
add_files src/text.h
for {set i 1} {$i <= 6} {incr i} {
    if {[file exists src/weight$i.dat]} { add_files src/weight$i.dat }
}
open_solution "solution1"
set_part {xc7z020clg400-1} -tool vivado
create_clock -period 10 -name default
csynth_design
set export_status [catch {export_design -rtl verilog -format ip_catalog -version "1.0"} export_msg]
if {$export_status} {
    puts "export_design returned: $export_msg"
    puts "Retrying IP pack with fixed core_revision for Vivado HLS 2017.4."
    set ip_pack_tcl "hls_mnist_recognition_video/solution1/impl/ip/run_ippack.tcl"
    if {[file exists $ip_pack_tcl]} {
        set fp [open $ip_pack_tcl r]
        set data [read $fp]
        close $fp
        regsub {set Revision    "[0-9]+"} $data {set Revision    "1"} data
        set fp [open $ip_pack_tcl w]
        puts -nonewline $fp $data
        close $fp
        set vivado_bin [file normalize [file join $::env(XILINX_VIVADO) bin vivado.bat]]
        exec $vivado_bin -mode batch -source $ip_pack_tcl -notrace >&@ stdout <@ stdin
    } else {
        error "Cannot find generated IP pack script: $ip_pack_tcl"
    }
}
