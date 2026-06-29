open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
update_ip_catalog
report_ip_status -file {D:/Download/expreience/hls_test/ip_status_before_upgrade.rpt}
set ips [get_ips -quiet system_video_top_0_0]
puts "UPGRADING=$ips"
if {[llength $ips] > 0} {
  upgrade_ip $ips
}
report_ip_status -file {D:/Download/expreience/hls_test/ip_status_after_upgrade.rpt}
generate_target all [get_files {D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd}]
validate_bd_design
save_bd_design
exit
