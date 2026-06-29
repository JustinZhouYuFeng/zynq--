`timescale 1ns/1ps

module vivado_video_top_recognition_tb;
  localparam integer WIDTH = 1280;
  localparam integer HEIGHT = 720;
  localparam integer PIXELS = WIDTH * HEIGHT;
  localparam integer MAX_CYCLES_PER_DIGIT = 1500000;

  reg ap_clk = 1'b0;
  reg ap_rst_n = 1'b0;

  always #5 ap_clk = ~ap_clk;

  reg [23:0] frame_mem [0:PIXELS-1];

  reg [4:0]  s_axi_CRTL_BUS_AWADDR = 0;
  reg        s_axi_CRTL_BUS_AWVALID = 0;
  wire       s_axi_CRTL_BUS_AWREADY;
  reg [31:0] s_axi_CRTL_BUS_WDATA = 0;
  reg [3:0]  s_axi_CRTL_BUS_WSTRB = 4'hf;
  reg        s_axi_CRTL_BUS_WVALID = 0;
  wire       s_axi_CRTL_BUS_WREADY;
  wire [1:0] s_axi_CRTL_BUS_BRESP;
  wire       s_axi_CRTL_BUS_BVALID;
  reg        s_axi_CRTL_BUS_BREADY = 1;
  reg [4:0]  s_axi_CRTL_BUS_ARADDR = 0;
  reg        s_axi_CRTL_BUS_ARVALID = 0;
  wire       s_axi_CRTL_BUS_ARREADY;
  wire [31:0] s_axi_CRTL_BUS_RDATA;
  wire [1:0] s_axi_CRTL_BUS_RRESP;
  wire       s_axi_CRTL_BUS_RVALID;
  reg        s_axi_CRTL_BUS_RREADY = 1;

  wire interrupt;

  reg        input_axi_TVALID = 0;
  wire       input_axi_TREADY;
  reg [23:0] input_axi_TDATA = 0;
  reg [0:0]  input_axi_TDEST = 0;
  reg [2:0]  input_axi_TKEEP = 3'h7;
  reg [2:0]  input_axi_TSTRB = 3'h7;
  reg [0:0]  input_axi_TUSER = 0;
  reg [0:0]  input_axi_TLAST = 0;
  reg [0:0]  input_axi_TID = 0;

  wire       output_axi_TVALID;
  reg        output_axi_TREADY = 1;
  wire [23:0] output_axi_TDATA;
  wire [0:0] output_axi_TDEST;
  wire [2:0] output_axi_TKEEP;
  wire [2:0] output_axi_TSTRB;
  wire [0:0] output_axi_TUSER;
  wire [0:0] output_axi_TLAST;
  wire [0:0] output_axi_TID;

  wire pix_dealed_Clk_A;
  wire pix_dealed_Rst_A;
  wire pix_dealed_EN_A;
  wire [3:0] pix_dealed_WEN_A;
  wire [31:0] pix_dealed_Addr_A;
  wire [31:0] pix_dealed_Din_A;
  reg  [31:0] pix_dealed_Dout_A = 0;

  wire mnist_pix_Clk_A;
  wire mnist_pix_Rst_A;
  wire mnist_pix_EN_A;
  wire [3:0] mnist_pix_WEN_A;
  wire [31:0] mnist_pix_Addr_A;
  wire [31:0] mnist_pix_Din_A;
  reg  [31:0] mnist_pix_Dout_A = 0;

  integer in_idx;
  integer out_idx;
  integer sof_count;
  integer tlast_count;
  integer blue_count;
  integer first_blue_idx;
  integer timeout_cycles;
  integer x_pos;
  integer done_stream;
  integer pass_count;
  integer total_count;

  reg [31:0] ap_ctrl_value;
  reg [31:0] digit_count_value;
  reg [31:0] digit_out_value;
  reg [31:0] digit_count_vld;
  reg [31:0] digit_out_vld;

  system_video_top_0_0 dut (
    .s_axi_CRTL_BUS_AWADDR(s_axi_CRTL_BUS_AWADDR),
    .s_axi_CRTL_BUS_AWVALID(s_axi_CRTL_BUS_AWVALID),
    .s_axi_CRTL_BUS_AWREADY(s_axi_CRTL_BUS_AWREADY),
    .s_axi_CRTL_BUS_WDATA(s_axi_CRTL_BUS_WDATA),
    .s_axi_CRTL_BUS_WSTRB(s_axi_CRTL_BUS_WSTRB),
    .s_axi_CRTL_BUS_WVALID(s_axi_CRTL_BUS_WVALID),
    .s_axi_CRTL_BUS_WREADY(s_axi_CRTL_BUS_WREADY),
    .s_axi_CRTL_BUS_BRESP(s_axi_CRTL_BUS_BRESP),
    .s_axi_CRTL_BUS_BVALID(s_axi_CRTL_BUS_BVALID),
    .s_axi_CRTL_BUS_BREADY(s_axi_CRTL_BUS_BREADY),
    .s_axi_CRTL_BUS_ARADDR(s_axi_CRTL_BUS_ARADDR),
    .s_axi_CRTL_BUS_ARVALID(s_axi_CRTL_BUS_ARVALID),
    .s_axi_CRTL_BUS_ARREADY(s_axi_CRTL_BUS_ARREADY),
    .s_axi_CRTL_BUS_RDATA(s_axi_CRTL_BUS_RDATA),
    .s_axi_CRTL_BUS_RRESP(s_axi_CRTL_BUS_RRESP),
    .s_axi_CRTL_BUS_RVALID(s_axi_CRTL_BUS_RVALID),
    .s_axi_CRTL_BUS_RREADY(s_axi_CRTL_BUS_RREADY),
    .ap_clk(ap_clk),
    .ap_rst_n(ap_rst_n),
    .interrupt(interrupt),
    .input_axi_TVALID(input_axi_TVALID),
    .input_axi_TREADY(input_axi_TREADY),
    .input_axi_TDATA(input_axi_TDATA),
    .input_axi_TDEST(input_axi_TDEST),
    .input_axi_TKEEP(input_axi_TKEEP),
    .input_axi_TSTRB(input_axi_TSTRB),
    .input_axi_TUSER(input_axi_TUSER),
    .input_axi_TLAST(input_axi_TLAST),
    .input_axi_TID(input_axi_TID),
    .output_axi_TVALID(output_axi_TVALID),
    .output_axi_TREADY(output_axi_TREADY),
    .output_axi_TDATA(output_axi_TDATA),
    .output_axi_TDEST(output_axi_TDEST),
    .output_axi_TKEEP(output_axi_TKEEP),
    .output_axi_TSTRB(output_axi_TSTRB),
    .output_axi_TUSER(output_axi_TUSER),
    .output_axi_TLAST(output_axi_TLAST),
    .output_axi_TID(output_axi_TID),
    .pix_dealed_Clk_A(pix_dealed_Clk_A),
    .pix_dealed_Rst_A(pix_dealed_Rst_A),
    .pix_dealed_EN_A(pix_dealed_EN_A),
    .pix_dealed_WEN_A(pix_dealed_WEN_A),
    .pix_dealed_Addr_A(pix_dealed_Addr_A),
    .pix_dealed_Din_A(pix_dealed_Din_A),
    .pix_dealed_Dout_A(pix_dealed_Dout_A),
    .mnist_pix_Clk_A(mnist_pix_Clk_A),
    .mnist_pix_Rst_A(mnist_pix_Rst_A),
    .mnist_pix_EN_A(mnist_pix_EN_A),
    .mnist_pix_WEN_A(mnist_pix_WEN_A),
    .mnist_pix_Addr_A(mnist_pix_Addr_A),
    .mnist_pix_Din_A(mnist_pix_Din_A),
    .mnist_pix_Dout_A(mnist_pix_Dout_A)
  );

  task axi_write;
    input [4:0] addr;
    input [31:0] data;
    reg aw_done;
    reg w_done;
    begin
      @(posedge ap_clk);
      s_axi_CRTL_BUS_AWADDR <= addr;
      s_axi_CRTL_BUS_WDATA <= data;
      s_axi_CRTL_BUS_AWVALID <= 1'b1;
      s_axi_CRTL_BUS_WVALID <= 1'b1;
      aw_done = 1'b0;
      w_done = 1'b0;
      while (!aw_done || !w_done) begin
        @(posedge ap_clk);
        if (s_axi_CRTL_BUS_AWVALID && s_axi_CRTL_BUS_AWREADY) begin
          s_axi_CRTL_BUS_AWVALID <= 1'b0;
          aw_done = 1'b1;
        end
        if (s_axi_CRTL_BUS_WVALID && s_axi_CRTL_BUS_WREADY) begin
          s_axi_CRTL_BUS_WVALID <= 1'b0;
          w_done = 1'b1;
        end
      end
      wait (s_axi_CRTL_BUS_BVALID);
      @(posedge ap_clk);
    end
  endtask

  task axi_read;
    input [4:0] addr;
    output [31:0] data;
    begin
      @(posedge ap_clk);
      s_axi_CRTL_BUS_ARADDR <= addr;
      s_axi_CRTL_BUS_ARVALID <= 1'b1;
      while (!(s_axi_CRTL_BUS_ARVALID && s_axi_CRTL_BUS_ARREADY)) begin
        @(posedge ap_clk);
      end
      s_axi_CRTL_BUS_ARVALID <= 1'b0;
      wait (s_axi_CRTL_BUS_RVALID);
      data = s_axi_CRTL_BUS_RDATA;
      @(posedge ap_clk);
    end
  endtask

  task load_digit_frame;
    input integer digit;
    begin
      case (digit)
        0: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_0.mem", frame_mem);
        1: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_1.mem", frame_mem);
        2: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_2.mem", frame_mem);
        3: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_3.mem", frame_mem);
        4: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_4.mem", frame_mem);
        5: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_5.mem", frame_mem);
        6: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_6.mem", frame_mem);
        7: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_7.mem", frame_mem);
        8: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_8.mem", frame_mem);
        9: $readmemh("D:/Download/expreience/hls_test/vivado_video_top_9.mem", frame_mem);
      endcase
    end
  endtask

  task run_digit;
    input integer expected_digit;
    begin
      load_digit_frame(expected_digit);

      in_idx = 0;
      out_idx = 0;
      sof_count = 0;
      tlast_count = 0;
      blue_count = 0;
      first_blue_idx = -1;
      timeout_cycles = 0;
      done_stream = 0;

      axi_write(5'h00, 32'h00000001);

      fork
        begin
          while (in_idx < PIXELS) begin
            @(negedge ap_clk);
            input_axi_TVALID = 1'b1;
            input_axi_TDATA = frame_mem[in_idx];
            input_axi_TUSER = (in_idx == 0);
            input_axi_TLAST = ((in_idx % WIDTH) == WIDTH - 1);
            @(posedge ap_clk);
            if (input_axi_TVALID && input_axi_TREADY) begin
              if (in_idx < 3) begin
                $display("RTL_SAMPLE_IN digit=%0d idx=%0d data=%06h user=%0d last=%0d",
                         expected_digit, in_idx, input_axi_TDATA, input_axi_TUSER, input_axi_TLAST);
              end
              in_idx = in_idx + 1;
            end
          end
          @(negedge ap_clk);
          input_axi_TVALID = 1'b0;
          input_axi_TUSER = 1'b0;
          input_axi_TLAST = 1'b0;
        end
        begin
          while (!done_stream && timeout_cycles < MAX_CYCLES_PER_DIGIT) begin
            @(posedge ap_clk);
            timeout_cycles = timeout_cycles + 1;
            if (output_axi_TVALID && output_axi_TREADY) begin
              x_pos = out_idx % WIDTH;
              if (out_idx < 3) begin
                $display("RTL_SAMPLE_OUT digit=%0d idx=%0d data=%06h user=%0d last=%0d",
                         expected_digit, out_idx, output_axi_TDATA, output_axi_TUSER, output_axi_TLAST);
              end
              if (output_axi_TUSER) sof_count = sof_count + 1;
              if (output_axi_TLAST) begin
                tlast_count = tlast_count + 1;
                if (x_pos != WIDTH - 1) begin
                  $display("RTL_RECOG_FAIL digit=%0d reason=bad_tlast x=%0d out_idx=%0d",
                           expected_digit, x_pos, out_idx);
                  $finish;
                end
              end
              if (output_axi_TDATA == 24'h0000ff) begin
                blue_count = blue_count + 1;
                if (first_blue_idx < 0) begin
                  first_blue_idx = out_idx;
                end
              end
              out_idx = out_idx + 1;
              if (out_idx == PIXELS) begin
                done_stream = 1;
              end
            end
          end
        end
      join

      if (timeout_cycles >= MAX_CYCLES_PER_DIGIT) begin
        $display("RTL_RECOG_FAIL digit=%0d reason=stream_timeout in=%0d out=%0d",
                 expected_digit, in_idx, out_idx);
        $finish;
      end

      ap_ctrl_value = 0;
      while ((ap_ctrl_value[1] == 1'b0) && timeout_cycles < MAX_CYCLES_PER_DIGIT) begin
        axi_read(5'h00, ap_ctrl_value);
        timeout_cycles = timeout_cycles + 1;
      end

      if (ap_ctrl_value[1] == 1'b0) begin
        $display("RTL_RECOG_FAIL digit=%0d reason=ap_done_timeout ctrl=%08h",
                 expected_digit, ap_ctrl_value);
        $finish;
      end

      axi_read(5'h10, digit_count_value);
      axi_read(5'h14, digit_count_vld);
      axi_read(5'h18, digit_out_value);
      axi_read(5'h1c, digit_out_vld);

      $display("RTL_RECOG_RESULT expected=%0d count=%0d count_vld=%0d out=%0d out_vld=%0d in=%0d out_pixels=%0d sof=%0d tlast=%0d blue=%0d first_blue=%0d ctrl=%08h",
               expected_digit, digit_count_value, digit_count_vld[0], digit_out_value, digit_out_vld[0],
               in_idx, out_idx, sof_count, tlast_count, blue_count, first_blue_idx, ap_ctrl_value);

      total_count = total_count + 1;
      if (digit_count_value == 1 && digit_count_vld[0] && digit_out_vld[0] &&
          digit_out_value == expected_digit && in_idx == PIXELS && out_idx == PIXELS &&
          sof_count == 1 && tlast_count == HEIGHT && blue_count > 0) begin
        pass_count = pass_count + 1;
      end else begin
        $display("RTL_RECOG_FAIL expected=%0d got=%0d", expected_digit, digit_out_value);
        $finish;
      end

      repeat (20) @(posedge ap_clk);
    end
  endtask

  integer digit;

  initial begin
    repeat (20) @(posedge ap_clk);
    ap_rst_n <= 1'b1;
    repeat (20) @(posedge ap_clk);

    pass_count = 0;
    total_count = 0;

    for (digit = 0; digit < 10; digit = digit + 1) begin
      run_digit(digit);
    end

    $display("RTL_RECOG_ALL_PASS pass=%0d total=%0d", pass_count, total_count);
    $finish;
  end
endmodule
