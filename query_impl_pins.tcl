open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
open_run impl_1
puts "FROM_PINS=[llength [get_pins -quiet {system_i/rst_ps7_0_100M/U0/PR_OUT_DFF[*].FDRE_PER/Q}]]"
puts "VID_RESET_PINS"
foreach p [get_pins -hierarchical -quiet *fifo_overflow_from_coupler_cnt_reg*] { puts $p }
puts "ALL VID IN R SAMPLE"
set n 0
foreach p [get_pins -hierarchical -quiet *v_vid_in_axi4s_0*] {
  if {[regexp {/R$} $p]} { puts $p; incr n; if {$n > 60} {break} }
}
puts "ALL VID OUT R SAMPLE"
set n 0
foreach p [get_pins -hierarchical -quiet *v_axi4s_vid_out_0*] {
  if {[regexp {/R$} $p]} { puts $p; incr n; if {$n > 60} {break} }
}
exit
