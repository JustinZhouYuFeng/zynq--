open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
open_bd_design [get_files */system.bd]
puts "=== INPUT INTERFACE NET ==="
puts [get_bd_intf_nets -of_objects [get_bd_intf_pins video_top_0/input_axi]]
puts "=== OUTPUT INTERFACE NET ==="
puts [get_bd_intf_nets -of_objects [get_bd_intf_pins video_top_0/output_axi]]
puts "=== INPUT PIN NETS ==="
foreach p [get_bd_pins video_top_0/input_axi_*] { puts "$p -> [get_bd_nets -of_objects $p]" }
puts "=== SOURCE PIN NETS ==="
foreach p [get_bd_pins v_vid_in_axi4s_0/m_axis_video_*] { puts "$p -> [get_bd_nets -of_objects $p]" }
validate_bd_design
exit
