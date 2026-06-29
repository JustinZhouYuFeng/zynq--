open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
open_bd_design [get_files */system.bd]

set src_if [get_bd_intf_pins v_vid_in_axi4s_0/video_out]
set hls_in [get_bd_intf_pins video_top_0/input_axi]
set hls_out [get_bd_intf_pins video_top_0/output_axi]
set vdma_if [get_bd_intf_pins axi_vdma_0/S_AXIS_S2MM]

if {[llength $src_if] != 1 || [llength $hls_in] != 1 ||
    [llength $hls_out] != 1 || [llength $vdma_if] != 1} {
    error "Required AXI4-Stream interface pin was not found"
}

connect_bd_intf_net $src_if $hls_in
connect_bd_intf_net $hls_out $vdma_if

validate_bd_design
save_bd_design

puts "INPUT_NET=[get_bd_intf_nets -of_objects $hls_in]"
puts "OUTPUT_NET=[get_bd_intf_nets -of_objects $hls_out]"

generate_target all [get_files */system.bd]
make_wrapper -files [get_files */system.bd] -top -import -force
update_compile_order -fileset sources_1
exit
