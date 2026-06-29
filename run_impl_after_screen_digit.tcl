open_project D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr
reset_run synth_1
launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
open_run impl_1
report_timing_summary -file D:/Download/expreience/hls_test/timing_after_screen_digit.rpt
report_utilization -file D:/Download/expreience/hls_test/util_after_screen_digit.rpt
puts "IMPL_STATUS=[get_property STATUS [get_runs impl_1]]"
puts "BITSTREAM=D:/Download/expreience/hands_recognization/HandwrittenRcognition.runs/impl_1/system_wrapper.bit"
exit
