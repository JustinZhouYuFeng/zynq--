open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
open_bd_design [get_files */system.bd]

puts "=== INTERFACE CONNECTIONS ==="
foreach p [get_bd_intf_pins -hier] {
    set mode [get_property MODE $p]
    set nets [get_bd_intf_nets -quiet -of_objects $p]
    if {[llength $nets] == 0} {
        puts "UNCONNECTED_INTF $mode $p"
    }
}

puts "=== UNCONNECTED INPUT PINS ==="
foreach p [get_bd_pins -hier -filter {DIR == I}] {
    if {[llength [get_bd_nets -quiet -of_objects $p]] == 0 &&
        [llength [get_bd_intf_nets -quiet -of_objects $p]] == 0} {
        puts "UNCONNECTED_INPUT $p TYPE=[get_property TYPE $p]"
    }
}

puts "=== VIDEO CHAIN ==="
foreach p {
    capture_rgb565_data_0/rgb565
    v_vid_in_axi4s_0/vid_io_in
    v_vid_in_axi4s_0/video_out
    video_top_0/input_axi
    video_top_0/output_axi
    axi_vdma_0/S_AXIS_S2MM
    axi_vdma_0/M_AXIS_MM2S
    v_axi4s_vid_out_0/video_in
    v_axi4s_vid_out_0/vid_io_out
} {
    set obj [get_bd_intf_pins -quiet $p]
    if {[llength $obj]} { puts "$p -> [get_bd_intf_nets -quiet -of_objects $obj]" }
}

puts "=== ADDRESS SEGMENTS ==="
foreach s [get_bd_addr_segs -hier] {
    puts "$s OFFSET=[get_property OFFSET $s] RANGE=[get_property RANGE $s]"
}

validate_bd_design -force
exit
