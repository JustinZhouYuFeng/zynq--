open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
reset_run synth_1
launch_runs synth_1 -jobs 4
wait_on_run synth_1
set status [get_property STATUS [get_runs synth_1]]
puts "SYNTH_STATUS=$status"
if {![string match "synth_design Complete*" $status]} {
    error "Synthesis did not complete successfully: $status"
}
open_run synth_1
report_utilization -file {D:/Download/expreience/hls_test/full_synth_utilization.rpt}
report_timing_summary -file {D:/Download/expreience/hls_test/full_synth_timing.rpt}
exit
