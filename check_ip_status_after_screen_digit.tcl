open_project D:/Download/expreience/hands_recognization/HandwrittenRcognition.xpr
update_ip_catalog
report_ip_status -file D:/Download/expreience/hls_test/ip_status_after_screen_digit.rpt
set ips [get_ips -quiet *video_top*]
puts "video_top IPs: $ips"
foreach ip $ips {
  puts "$ip status=[get_property STATUS $ip] upgrade=[get_property UPGRADE_VERSIONS $ip]"
}
exit
