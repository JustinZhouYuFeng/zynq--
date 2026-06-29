open_project D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr
open_bd_design D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd
puts "--- video_top_0 interface pins ---"
foreach p [get_bd_intf_pins /video_top_0/*] {
  set n [get_bd_intf_nets -quiet -of_objects $p]
  puts "$p => $n"
}
puts "--- video_top_0 scalar pins ---"
foreach p [get_bd_pins /video_top_0/*] {
  set n [get_bd_nets -quiet -of_objects $p]
  puts "$p => $n"
}
puts "--- address segments ---"
foreach s [get_bd_addr_segs -quiet -of_objects [get_bd_addr_spaces /processing_system7_0/Data]] {
  puts "$s offset=[get_property OFFSET $s] range=[get_property RANGE $s]"
}
exit
