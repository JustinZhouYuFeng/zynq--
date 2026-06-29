open_project D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr
open_bd_design D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd
puts "CELLS:"
foreach c [lsort [get_bd_cells -quiet *]] {
    puts "  $c : [get_property VLNV $c]"
}
puts "INTF_PINS:"
foreach p [lsort [get_bd_intf_pins -quiet */*]] {
    puts "  $p"
}
puts "PINS_VIDEO_TOP:"
foreach p [lsort [get_bd_pins -quiet video_top_0/*]] {
    puts "  $p DIR=[get_property DIR $p] TYPE=[get_property TYPE $p]"
}
puts "PINS_NET_TOP:"
foreach p [lsort [get_bd_pins -quiet net_top_0/*]] {
    puts "  $p DIR=[get_property DIR $p] TYPE=[get_property TYPE $p]"
}
puts "NETS_RELEVANT:"
foreach n [lsort [get_bd_nets -quiet *]] {
    set pins [get_bd_pins -quiet -of_objects $n]
    set line "$n ->"
    foreach p $pins { append line " $p" }
    if {[regexp {video_top|net_top|v_vid_in_axi4s|axi_vdma|xlconstant|bram} $line]} {
        puts "  $line"
    }
}
puts "INTF_NETS_RELEVANT:"
foreach n [lsort [get_bd_intf_nets -quiet *]] {
    set pins [get_bd_intf_pins -quiet -of_objects $n]
    set line "$n ->"
    foreach p $pins { append line " $p" }
    if {[regexp {video_top|net_top|v_vid_in_axi4s|axi_vdma|bram|processing_system7|ps7_0_axi_periph} $line]} {
        puts "  $line"
    }
}
close_project
