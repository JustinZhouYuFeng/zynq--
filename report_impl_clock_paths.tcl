open_project {D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr}
open_run impl_1
report_timing -from [get_clocks clk_fpga_0] -to [get_clocks cam_pclk] -max_paths 20 -nworst 20 -file {D:/Download/expreience/hls_test/impl_clk_fpga0_to_cam_pclk_paths.rpt}
report_clock_interaction -file {D:/Download/expreience/hls_test/impl_clock_interaction.rpt}
exit
