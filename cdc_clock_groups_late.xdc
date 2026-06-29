# Camera pixel clock and PS fabric clock cross through Xilinx video CDC/FIFO IP.
# Keep these domains asynchronous so Vivado does not time direct setup paths
# between clk_fpga_0 and cam_pclk.
set_clock_groups -asynchronous \
    -group [get_clocks -include_generated_clocks clk_fpga_0] \
    -group [get_clocks -include_generated_clocks cam_pclk]
