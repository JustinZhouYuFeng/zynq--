open_project D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr
open_bd_design D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd
validate_bd_design
save_bd_design
generate_target all [get_files D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd]
make_wrapper -files [get_files D:/Download/expreience/hands_recognization/HandwrittenRcognition.srcs/sources_1/bd/system/system.bd] -top -import
update_compile_order -fileset sources_1
close_project
