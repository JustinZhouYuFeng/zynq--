open_project D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr
update_ip_catalog
open_bd_design D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd
upgrade_ip [get_ips system_video_top_0_0]
validate_bd_design
save_bd_design
reset_target all [get_files D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd]
generate_target all [get_files D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd]
export_ip_user_files -of_objects [get_files D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd] -no_script -sync -force -quiet
report_ip_status -file D:/Download/expreience/hls_test/ip_status_after_upgrade_screen_digit.rpt
exit
