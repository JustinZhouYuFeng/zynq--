open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
open_bd_design [get_files */system.bd]

# Correct result-memory ownership: the CPU reads mnist_pix[10], while
# pix_dealed[784] only needs private storage for the HLS core.
set mnist_if [get_bd_intf_pins video_top_0/mnist_pix_PORTA]
set pixels_if [get_bd_intf_pins video_top_0/pix_dealed_PORTA]
set shared_bram_if [get_bd_intf_pins blk_mem_gen_0/BRAM_PORTA]
set private_bram_if [get_bd_intf_pins video_top_0_bram/BRAM_PORTA]

foreach p [list $mnist_if $pixels_if $shared_bram_if $private_bram_if] {
    set n [get_bd_intf_nets -quiet -of_objects $p]
    if {[llength $n]} { delete_bd_objs $n }
}
connect_bd_intf_net $mnist_if $shared_bram_if
connect_bd_intf_net $pixels_if $private_bram_if

# Add explicit logic levels for clock enables and optional AXIS enable.
if {[llength [get_bd_cells -quiet xlconstant_one]] == 0} {
    create_bd_cell -type ip -vlnv xilinx.com:ip:xlconstant:1.1 xlconstant_one
    set_property -dict [list CONFIG.CONST_VAL {1} CONFIG.CONST_WIDTH {1}] \
        [get_bd_cells xlconstant_one]
}

set ce_pins [list \
    v_vid_in_axi4s_0/aclken \
    v_vid_in_axi4s_0/axis_enable \
    v_axi4s_vid_out_0/aclken \
    v_axi4s_vid_out_0/vid_io_out_ce \
    v_tc_0/clken \
    v_tc_0/s_axi_aclken]
foreach name $ce_pins {
    set p [get_bd_pins -quiet $name]
    if {[llength $p] && [llength [get_bd_nets -quiet -of_objects $p]] == 0} {
        connect_bd_net [get_bd_pins xlconstant_one/dout] $p
    }
}

# AXI resets are active low; native-video resets are active high.
set aresetn [get_bd_pins rst_ps7_0_100M/peripheral_aresetn]
foreach name {v_vid_in_axi4s_0/aresetn} {
    set p [get_bd_pins -quiet $name]
    if {[llength $p] && [llength [get_bd_nets -quiet -of_objects $p]] == 0} {
        connect_bd_net $aresetn $p
    }
}

set reset_hi [get_bd_pins rst_ps7_0_100M/peripheral_reset]
foreach name {v_vid_in_axi4s_0/vid_io_in_reset v_axi4s_vid_out_0/vid_io_out_reset} {
    set p [get_bd_pins -quiet $name]
    if {[llength $p] && [llength [get_bd_nets -quiet -of_objects $p]] == 0} {
        connect_bd_net $reset_hi $p
    }
}

validate_bd_design -force
save_bd_design
generate_target all [get_files */system.bd]
make_wrapper -files [get_files */system.bd] -top -import -force
update_compile_order -fileset sources_1

puts "MNIST_RESULT_NET=[get_bd_intf_nets -of_objects $mnist_if]"
puts "PIXELS_PRIVATE_NET=[get_bd_intf_nets -of_objects $pixels_if]"
puts "VIDEO_INPUT_NET=[get_bd_intf_nets -of_objects [get_bd_intf_pins video_top_0/input_axi]]"
puts "VIDEO_OUTPUT_NET=[get_bd_intf_nets -of_objects [get_bd_intf_pins video_top_0/output_axi]]"
exit
