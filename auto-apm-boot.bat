# RGL APM Auto 0.1.4 - opt-in, one attempt
abort if not xmb
abort if L1
abort if not exist /dev_hdd0/game/RGLHD0003/USRDIR/auto.enabled
abort if exist /dev_hdd0/game/RGLHD0003/USRDIR/auto.pending
abort if exist /dev_hdd0/game/RGLHD0003/USRDIR/auto.running
abort if exist /dev_hdd0/game/RGLHD0003/USRDIR/pending.lock
abort if not exist /dev_hdd0/game/RGLHD0003/USRDIR/original.bin
abort if not exist /dev_hdd0/game/RGLHD0004/USRDIR/EBOOT.BIN
logfile /dev_hdd0/game/RGLHD0003/USRDIR/auto-launch.log
log Debug
fcopy /dev_hdd0/game/RGLHD0003/USRDIR/auto.enabled=/dev_hdd0/game/RGLHD0003/USRDIR/auto.pending
abort if not exist /dev_hdd0/game/RGLHD0003/USRDIR/auto.pending
/app_home.ps3/dev_hdd0/game/RGLHD0004
wait 2
abort if not xmb
abort if not exist /app_home/PS3_GAME/USRDIR/EBOOT.BIN
/xmb.ps3$close_all_list
wait 1
/xmb.ps3$focus_category%20game
wait 1
/xmb.ps3$focus_segment_index%20seg_gamedebug
wait 2
abort if not xmb
/xmb.ps3$exec_push
wait 8
wait xmb
abort if not xmb
abort if exist /dev_hdd0/game/RGLHD0003/USRDIR/auto.pending
/app_home.ps3
log RGL APM completed and XMB mapping cleared
