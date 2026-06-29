open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
set stale_sim_files [get_files -quiet *system_video_top_0_0_sim_netlist.v]
if {[llength $stale_sim_files] > 0} {
    remove_files $stale_sim_files
}
foreach subcore_tcl [glob {D:/Download/expreience/hls_test/hls/hls_mnist_recognition/hls_mnist_recognition_video/solution1/impl/ip/subcore/*_ip.tcl}] {
    set subcore_name [file rootname [file tail $subcore_tcl]]
    regsub {_ip$} $subcore_name {} subcore_name
    if {[llength [get_ips -quiet $subcore_name]] == 0} {
        source $subcore_tcl
    } else {
        generate_target {synthesis simulation} [get_files ${subcore_name}.xci]
    }
}
add_files -fileset sim_1 -norecurse {D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/ip/system_video_top_0_0/synth/system_video_top_0_0.v}
add_files -fileset sim_1 -norecurse [glob {D:/Download/expreience/hls_test/hls/hls_mnist_recognition/hls_mnist_recognition_video/solution1/impl/ip/hdl/verilog/*.v}]
add_files -fileset sim_1 -norecurse {D:/Download/expreience/hls_test/vivado_video_top_tb.v}
set_property top vivado_video_top_tb [get_filesets sim_1]
set_property top_lib xil_defaultlib [get_filesets sim_1]
launch_simulation -simset sim_1 -mode behavioral
run all
exit
