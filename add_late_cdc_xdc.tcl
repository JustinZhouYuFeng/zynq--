open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
set xdc {D:/Download/expreience/hls_test/cdc_clock_groups_late.xdc}
if {[llength [get_files -quiet $xdc]] == 0} {
  add_files -fileset constrs_1 -norecurse $xdc
}
set_property PROCESSING_ORDER LATE [get_files $xdc]
set_property USED_IN {synthesis implementation} [get_files $xdc]
close_project
exit
