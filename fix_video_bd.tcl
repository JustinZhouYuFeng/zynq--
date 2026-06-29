open_project D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr
set_property ip_repo_paths [list \
    D:/Download/expreience/hands_recognization/ip_core \
    D:/Download/expreience/hls_test/hls/hls_mnist_recognition/hls_mnist_recognition_video/solution1/impl \
] [current_project]
update_ip_catalog

open_bd_design D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd

# Remove the DDR-frame-buffer HLS IP that cannot sit in the video stream.
if {[llength [get_bd_cells -quiet net_top_0]]} {
    delete_bd_objs [get_bd_cells net_top_0]
}

# Remove a stale/incomplete video_top instance if the GUI created one.
if {[llength [get_bd_cells -quiet video_top_0]]} {
    delete_bd_objs [get_bd_cells video_top_0]
}

# Add the exported real-time video stream HLS IP.
create_bd_cell -type ip -vlnv xilinx.com:hls:video_top:1.0 video_top_0

# Keep only one recognizer in the camera path:
# camera AXIS -> video_top -> VDMA S2MM.
if {[llength [get_bd_intf_nets -quiet v_vid_in_axi4s_0_video_out]]} {
    delete_bd_objs [get_bd_intf_nets v_vid_in_axi4s_0_video_out]
}
if {[llength [get_bd_intf_nets -quiet video_top_0_output_axi]]} {
    delete_bd_objs [get_bd_intf_nets video_top_0_output_axi]
}
connect_bd_intf_net -intf_net v_vid_in_axi4s_0_video_out \
    [get_bd_intf_pins v_vid_in_axi4s_0/video_out] \
    [get_bd_intf_pins video_top_0/input_axi]
connect_bd_intf_net -intf_net video_top_0_output_axi \
    [get_bd_intf_pins video_top_0/output_axi] \
    [get_bd_intf_pins axi_vdma_0/S_AXIS_S2MM]

# Reuse the original BRAM visible to PS for the 10 class scores.
if {[llength [get_bd_intf_nets -quiet video_top_0_mnist_pix_PORTA]]} {
    delete_bd_objs [get_bd_intf_nets video_top_0_mnist_pix_PORTA]
}
connect_bd_intf_net -intf_net video_top_0_mnist_pix_PORTA \
    [get_bd_intf_pins video_top_0/mnist_pix_PORTA] \
    [get_bd_intf_pins blk_mem_gen_0/BRAM_PORTA]

# pix_dealed is debug-only. Give it a private BRAM so the HLS master BRAM
# interface is not left floating, without consuming an AXI address slot.
if {![llength [get_bd_cells -quiet blk_mem_gen_pix_dealed]]} {
    create_bd_cell -type ip -vlnv xilinx.com:ip:blk_mem_gen:8.4 blk_mem_gen_pix_dealed
}
if {[llength [get_bd_intf_nets -quiet video_top_0_pix_dealed_PORTA]]} {
    delete_bd_objs [get_bd_intf_nets video_top_0_pix_dealed_PORTA]
}
connect_bd_intf_net -intf_net video_top_0_pix_dealed_PORTA \
    [get_bd_intf_pins video_top_0/pix_dealed_PORTA] \
    [get_bd_intf_pins blk_mem_gen_pix_dealed/BRAM_PORTA]

# AXI-Lite control goes to the same PS interconnect slot previously occupied by net_top.
connect_bd_intf_net -intf_net ps7_0_axi_periph_M03_AXI \
    [get_bd_intf_pins ps7_0_axi_periph/M03_AXI] \
    [get_bd_intf_pins video_top_0/s_axi_CRTL_BUS]

# Clock and reset.
connect_bd_net -net processing_system7_0_FCLK_CLK0 \
    [get_bd_pins video_top_0/ap_clk]
connect_bd_net -net rst_ps7_0_100M_peripheral_aresetn \
    [get_bd_pins video_top_0/ap_rst_n]

# Private debug BRAM clock/reset. The HLS BRAM master drives its own port clock/reset,
# so no separate clocking is needed on that interface.

assign_bd_address
validate_bd_design
save_bd_design
close_project
