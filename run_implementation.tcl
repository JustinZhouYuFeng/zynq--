open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
reset_run impl_1
launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
set status [get_property STATUS [get_runs impl_1]]
puts "IMPL_STATUS=$status"
open_run impl_1
report_timing_summary -file {D:/Download/expreience/hls_test/full_impl_timing.rpt}
report_utilization -file {D:/Download/expreience/hls_test/full_impl_utilization.rpt}
exit
