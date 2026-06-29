open_project D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr
open_bd_design D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd
foreach n {/ps7_0_axi_periph_M03_AXI /v_vid_in_axi4s_0_video_out /video_top_0_output_axi /video_top_0_pix_dealed_PORTA /video_top_0_mnist_pix_PORTA} {
  puts "--- $n ---"
  puts [get_bd_intf_pins -quiet -of_objects [get_bd_intf_nets $n]]
}
exit
