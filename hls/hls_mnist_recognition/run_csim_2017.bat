@echo off
setlocal
cd /d "%~dp0"

if exist "D:\Download\vivado\Vivado\2017.4\bin\vivado_hls.bat" (
  call "D:\Download\vivado\Vivado\2017.4\bin\vivado_hls.bat" -f run_csim_2017.tcl
) else if exist "E:\Xilinx\Vivado\2017.4\bin\vivado_hls.bat" (
  call "E:\Xilinx\Vivado\2017.4\bin\vivado_hls.bat" -f run_csim_2017.tcl
) else (
  vivado_hls -f run_csim_2017.tcl
)
